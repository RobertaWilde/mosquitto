/*
Copyright (c) 2011-2021 Roger Light <roger@atchoo.org>

All rights reserved. This program and the accompanying materials
are made available under the terms of the Eclipse Public License 2.0
and Eclipse Distribution License v1.0 which accompany this distribution.

The Eclipse Public License is available at
   https://www.eclipse.org/legal/epl-2.0/
and the Eclipse Distribution License is available at
  http://www.eclipse.org/org/documents/edl-v10.php.

SPDX-License-Identifier: EPL-2.0 OR BSD-3-Clause

Contributors:
   Roger Light - initial implementation and documentation.
*/

#include "config.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "acl_file.h"
#include "mosquitto.h"

enum acl__level_type {
	acl__level_literal,
	acl__level_plus,
	acl__level_hash,
};

struct acl__level {
	const char *start;
	size_t len;
	enum acl__level_type type;
};

struct acl__filter_cursor {
	const char *filter;
	size_t len;
	size_t pos;
	bool done;
};

static void acl__cursor_init(struct acl__filter_cursor *cursor, const char *filter)
{
	cursor->filter = filter;
	cursor->len = strlen(filter);
	cursor->pos = 0;
	cursor->done = false;
}

static bool acl__next_level(struct acl__filter_cursor *cursor, struct acl__level *level)
{
	const char *slash;
	size_t start;

	if(cursor->done){
		return false;
	}

	start = cursor->pos;
	slash = strchr(cursor->filter + start, '/');
	level->start = cursor->filter + start;
	if(slash){
		level->len = (size_t)(slash - level->start);
		cursor->pos = start + level->len + 1;
	}else{
		level->len = cursor->len - start;
		cursor->done = true;
	}

	if(level->len == 1 && level->start[0] == '+'){
		level->type = acl__level_plus;
	}else if(level->len == 1 && level->start[0] == '#'){
		level->type = acl__level_hash;
	}else{
		level->type = acl__level_literal;
	}
	return true;
}


static bool acl__root_compatible(const char *a, const char *b)
{
	return (a[0] == '$') == (b[0] == '$');
}


/* Return true if every topic matched by requested is also matched by allowed. */
static bool acl__filter_covers(const char *allowed, const char *requested)
{
	struct acl__filter_cursor a_cur, r_cur;
	struct acl__level a_level, r_level;
	bool a_has, r_has;

	if(!allowed || !requested || !allowed[0] || !requested[0]){
		return false;
	}
	if(!acl__root_compatible(allowed, requested)){
		return false;
	}

	acl__cursor_init(&a_cur, allowed);
	acl__cursor_init(&r_cur, requested);

	while(true){
		a_has = acl__next_level(&a_cur, &a_level);
		r_has = acl__next_level(&r_cur, &r_level);

		if(!a_has){
			/* The allowed filter cannot be shorter than the requested one. */
			return !r_has;
		}
		if(!r_has){
			/* A trailing # also matches the parent topic. */
			return a_level.type == acl__level_hash;
		}
		if(a_level.type == acl__level_hash){
			return true;
		}
		if(r_level.type == acl__level_hash){
			return false;
		}
		if(a_level.type == acl__level_plus){
			continue;
		}
		if(a_level.type != acl__level_literal
				|| r_level.type != acl__level_literal
				|| a_level.len != r_level.len
				|| memcmp(a_level.start, r_level.start, a_level.len)){
			return false;
		}
	}
}


/* Return true if there is at least one concrete topic matched by both filters. */
static bool acl__filter_intersects(const char *a, const char *b)
{
	struct acl__filter_cursor a_cur, b_cur;
	struct acl__level a_level, b_level;
	bool a_has, b_has;

	if(!a || !b || !a[0] || !b[0]){
		return false;
	}
	if(!acl__root_compatible(a, b)){
		return false;
	}

	acl__cursor_init(&a_cur, a);
	acl__cursor_init(&b_cur, b);

	while(true){
		a_has = acl__next_level(&a_cur, &a_level);
		b_has = acl__next_level(&b_cur, &b_level);

		if(!a_has || !b_has){
			/* # can consume zero levels, so it still intersects a parent. */
			if(!a_has && !b_has){
				return true;
			}else if(!a_has){
				return b_level.type == acl__level_hash;
			}else{
				return a_level.type == acl__level_hash;
			}
		}
		if(a_level.type == acl__level_hash || b_level.type == acl__level_hash){
			return true;
		}
		if(a_level.type == acl__level_plus || b_level.type == acl__level_plus){
			continue;
		}
		if(a_level.len != b_level.len || memcmp(a_level.start, b_level.start, a_level.len)){
			return false;
		}
	}
}


static bool acl__topic_has_wildcard(const char *topic)
{
	return strpbrk(topic, "+#") != NULL;
}


static int acl__topic_entry_add(struct acl__topic_entry **list, const char *filter)
{
	struct acl__topic_entry *entry;

	entry = mosquitto_calloc(1, sizeof(struct acl__topic_entry));
	if(!entry){
		return MOSQ_ERR_NOMEM;
	}
	entry->filter = mosquitto_strdup(filter);
	if(!entry->filter){
		mosquitto_FREE(entry);
		return MOSQ_ERR_NOMEM;
	}
	entry->wildcard = acl__topic_has_wildcard(filter);
	entry->next = *list;
	*list = entry;
	return MOSQ_ERR_SUCCESS;
}


static int acl__wildcard_cover_add(struct acl__wildcard_cover **coverage, struct acl__topic_entry *topic)
{
	struct acl__wildcard_cover *cover;
	const char *wildcard;

	cover = mosquitto_calloc(1, sizeof(struct acl__wildcard_cover));
	if(!cover){
		return MOSQ_ERR_NOMEM;
	}
	wildcard = strpbrk(topic->filter, "+#");
	cover->literal_prefix_len = wildcard ? (size_t)(wildcard - topic->filter) : strlen(topic->filter);
	cover->has_hash = strchr(topic->filter, '#') != NULL;
	cover->topic = topic;
	cover->next = *coverage;
	*coverage = cover;
	return MOSQ_ERR_SUCCESS;
}


static int acl__pattern_expand(const char *pattern, const char *clientid, const char *username, char **expanded)
{
	const char *p;
	const char *value;
	char *out;
	size_t outlen = 0;
	size_t value_len;
	bool level_start = true;

	*expanded = NULL;

	/* First pass validates substitutions and calculates the output size. */
	p = pattern;
	while(*p){
		if(level_start
				&& p[0] == '%'
				&& (p[1] == 'c' || p[1] == 'u')
				&& (p[2] == '/' || p[2] == '\0')){
			value = p[1] == 'c' ? clientid : username;
			if(!value || !value[0] || strchr(value, '/')){
				/* The existing ACL pattern semantics do not match here. */
				return MOSQ_ERR_SUCCESS;
			}
			outlen += strlen(value);
			p += 2;
			level_start = false;
		}else{
			if(*p == '/'){
				level_start = true;
			}else{
				level_start = false;
			}
			outlen++;
			p++;
		}
	}

	out = mosquitto_malloc(outlen + 1);
	if(!out){
		return MOSQ_ERR_NOMEM;
	}

	p = pattern;
	outlen = 0;
	level_start = true;
	while(*p){
		if(level_start
				&& p[0] == '%'
				&& (p[1] == 'c' || p[1] == 'u')
				&& (p[2] == '/' || p[2] == '\0')){
			value = p[1] == 'c' ? clientid : username;
			value_len = strlen(value);
			memcpy(out + outlen, value, value_len);
			outlen += value_len;
			p += 2;
			level_start = false;
		}else{
			if(*p == '/'){
				level_start = true;
			}else{
				level_start = false;
			}
			out[outlen++] = *p++;
		}
	}
	out[outlen] = '\0';
	*expanded = out;
	return MOSQ_ERR_SUCCESS;
}


static void acl__topic_entry_free(struct acl__topic_entry *entry)
{
	if(!entry){
		return;
	}
	mosquitto_FREE(entry->filter);
	mosquitto_FREE(entry);
}


static void acl__topic_list_free(struct acl__topic_entry *list)
{
	struct acl__topic_entry *entry;

	while(list){
		entry = list;
		list = list->next;
		acl__topic_entry_free(entry);
	}
}


static void acl__wildcard_coverage_free(struct acl__wildcard_cover *coverage)
{
	struct acl__wildcard_cover *cover;

	while(coverage){
		cover = coverage;
		coverage = coverage->next;
		mosquitto_FREE(cover);
	}
}


static void acl__client_free(struct acl__client *client)
{
	if(!client){
		return;
	}
	mosquitto_FREE(client->clientid);
	mosquitto_FREE(client->username);
	acl__topic_list_free(client->allowed_topics);
	acl__wildcard_coverage_free(client->wildcard_coverage);
	acl__topic_list_free(client->denied_topics);
	mosquitto_FREE(client);
}


void acl_file__client_cache_cleanup(struct acl_file_data *data)
{
	struct acl__client *client, *client_tmp;

	if(!data){
		return;
	}
	HASH_ITER(hh, data->acl_clients, client, client_tmp){
		HASH_DELETE(hh, data->acl_clients, client);
		acl__client_free(client);
	}
}


static void acl__client_cache_remove(struct acl_file_data *data, const struct mosquitto *context)
{
	struct acl__client *client;

	HASH_FIND_PTR(data->acl_clients, &context, client);
	if(client){
		HASH_DELETE(hh, data->acl_clients, client);
		acl__client_free(client);
	}
}


static int acl__client_add_rule(struct acl__client *client, const char *filter, int access)
{
	int rc;

	if(access == MOSQ_ACL_NONE){
		rc = acl__topic_entry_add(&client->denied_topics, filter);
	}else if(access & MOSQ_ACL_READ){
		struct acl__topic_entry *topic;
		struct acl__topic_entry *old_allowed = client->allowed_topics;
		struct acl__wildcard_cover *old_coverage = client->wildcard_coverage;

		rc = acl__topic_entry_add(&client->allowed_topics, filter);
		if(rc){
			return rc;
		}
		topic = client->allowed_topics;
		if(topic->wildcard){
			rc = acl__wildcard_cover_add(&client->wildcard_coverage, topic);
			if(rc){
				client->allowed_topics = old_allowed;
				client->wildcard_coverage = old_coverage;
				acl__topic_entry_free(topic);
				return rc;
			}
		}
	}else{
		rc = MOSQ_ERR_SUCCESS;
	}
	return rc;
}


static int acl__client_build(struct acl_file_data *data, const struct mosquitto *context, const char *clientid, const char *username, struct acl__client **result)
{
	struct acl__client *client;
	struct acl__user *acl_user = NULL;
	struct acl__entry *acl_entry;
	int rc = MOSQ_ERR_SUCCESS;

	client = mosquitto_calloc(1, sizeof(struct acl__client));
	if(!client){
		return MOSQ_ERR_NOMEM;
	}
	client->context = context;
	if(clientid){
		client->clientid = mosquitto_strdup(clientid);
		if(!client->clientid){
			acl__client_free(client);
			return MOSQ_ERR_NOMEM;
		}
	}
	if(username){
		client->username = mosquitto_strdup(username);
		if(!client->username){
			acl__client_free(client);
			return MOSQ_ERR_NOMEM;
		}
	}

	if(username){
		HASH_FIND(hh, data->acl_users, username, strlen(username), acl_user);
	}else{
		acl_user = &data->acl_anon;
	}

	if(acl_user){
		for(acl_entry = acl_user->acl; acl_entry; acl_entry = acl_entry->next){
			rc = acl__client_add_rule(client, acl_entry->topic, acl_entry->access);
			if(rc){
				acl__client_free(client);
				return rc;
			}
		}
	}

	for(acl_entry = data->acl_patterns; acl_entry; acl_entry = acl_entry->next){
		char *filter;

		rc = acl__pattern_expand(acl_entry->topic, clientid, username, &filter);
		if(rc){
			acl__client_free(client);
			return rc;
		}
		if(!filter){
			continue;
		}
		rc = acl__client_add_rule(client, filter, acl_entry->access);
		mosquitto_FREE(filter);
		if(rc){
			acl__client_free(client);
			return rc;
		}
	}

	HASH_ADD_PTR(data->acl_clients, context, client);
	*result = client;
	return MOSQ_ERR_SUCCESS;
}


static int acl__client_get(struct acl_file_data *data, const struct mosquitto *context, const char *clientid, const char *username, struct acl__client **result)
{
	struct acl__client *client;
	bool clientid_matches;
	bool username_matches;

	HASH_FIND_PTR(data->acl_clients, &context, client);
	if(client){
		clientid_matches = (client->clientid == NULL && clientid == NULL)
				|| (client->clientid && clientid && !strcmp(client->clientid, clientid));
		username_matches = (client->username == NULL && username == NULL)
				|| (client->username && username && !strcmp(client->username, username));
		if(clientid_matches && username_matches){
			*result = client;
			return MOSQ_ERR_SUCCESS;
		}
		acl__client_cache_remove(data, context);
	}

	return acl__client_build(data, context, clientid, username, result);
}


static int acl__check_subscription(struct mosquitto_evt_acl_check *ed, struct acl_file_data *data)
{
	struct acl__client *client;
	struct acl__topic_entry *topic;
	struct acl__wildcard_cover *coverage;
	const char *clientid;
	const char *username;
	const char *requested;
	const char *effective;
	const char *slash;
	bool requested_wildcard;
	int rc;

	if(!data->acl_file && !data->acl_users && !data->acl_patterns){
		return MOSQ_ERR_PLUGIN_IGNORE;
	}

	clientid = mosquitto_client_id(ed->client);
	username = mosquitto_client_username(ed->client);

	if(data->acl_patterns){
		if(username && strpbrk(username, "+#")){
			mosquitto_log_printf(MOSQ_LOG_NOTICE, "ACL denying access to client with dangerous username \"%s\"", username);
			return MOSQ_ERR_ACL_DENIED;
		}
		if(clientid && strpbrk(clientid, "+#")){
			mosquitto_log_printf(MOSQ_LOG_NOTICE, "ACL denying access to client with dangerous client id \"%s\"", clientid);
			return MOSQ_ERR_ACL_DENIED;
		}
	}

	requested = ed->topic;
	effective = requested;
	if(!strncmp(requested, "$share/", strlen("$share/"))){
		slash = strchr(requested + strlen("$share/"), '/');
		if(!slash || slash == requested + strlen("$share/") || slash[1] == '\0'){
			return MOSQ_ERR_ACL_DENIED;
		}
		effective = slash + 1;
	}

	rc = acl__client_get(data, ed->client, clientid, username, &client);
	if(rc){
		return rc;
	}

	/* A denied wildcard filter intersects the requested topic set when any
	 * concrete topic in that set is denied. */
	for(topic = client->denied_topics; topic; topic = topic->next){
		if(acl__filter_intersects(topic->filter, effective)){
			return MOSQ_ERR_ACL_DENIED;
		}
	}

	requested_wildcard = acl__topic_has_wildcard(effective);
	if(requested_wildcard){
		for(coverage = client->wildcard_coverage; coverage; coverage = coverage->next){
			if(acl__filter_covers(coverage->topic->filter, effective)){
				return MOSQ_ERR_SUCCESS;
			}
		}
	}else{
		for(topic = client->allowed_topics; topic; topic = topic->next){
			if(acl__filter_covers(topic->filter, effective)){
				return MOSQ_ERR_SUCCESS;
			}
		}
	}

	return MOSQ_ERR_ACL_DENIED;
}


int acl_file__disconnect(int event, void *event_data, void *userdata)
{
	struct mosquitto_evt_disconnect *ed = event_data;
	struct acl_file_data *data = userdata;

	UNUSED(event);

	if(data && ed && ed->client){
		acl__client_cache_remove(data, ed->client);
	}
	return MOSQ_ERR_SUCCESS;
}


int acl_file__check(int event, void *event_data, void *userdata)
{
	struct mosquitto_evt_acl_check *ed = event_data;
	struct acl__user *acl_user;
	struct acl__entry *acl_root;
	bool result;
	struct acl_file_data *data = userdata;
	const char *clientid;
	const char *username;

	UNUSED(event);

	// FIXME if(ed->client->bridge) return MOSQ_ERR_SUCCESS;
	if(ed->access == MOSQ_ACL_SUBSCRIBE){
		return acl__check_subscription(ed, data);
	}
	if(ed->access == MOSQ_ACL_UNSUBSCRIBE){
		return MOSQ_ERR_SUCCESS;                                                                        /* FIXME - implement ACL subscription strings. */

	}
	clientid = mosquitto_client_id(ed->client);
	username = mosquitto_client_username(ed->client);

	if(!data->acl_file && !data->acl_users && !data->acl_patterns){
		return MOSQ_ERR_PLUGIN_IGNORE;
	}

	if(username){
		HASH_FIND(hh, data->acl_users, username, strlen(username), acl_user);
	}else{
		acl_user = &data->acl_anon;
	}
	if(!acl_user && !data->acl_patterns){
		return MOSQ_ERR_ACL_DENIED;
	}

	if(acl_user){
		acl_root = acl_user->acl;
	}else{
		acl_root = NULL;
	}

	/* Loop through all ACLs for this client. ACL denials are iterated over first. */
	while(acl_root){
		/* Loop through the topic looking for matches to this ACL. */

		/* If subscription starts with $, acl_root->topic must also start with $. */
		if(ed->topic[0] == '$' && acl_root->topic[0] != '$'){
			acl_root = acl_root->next;
			continue;
		}
		mosquitto_topic_matches_sub(acl_root->topic, ed->topic, &result);
		if(result){
			if(acl_root->access == MOSQ_ACL_NONE){
				/* Access was explicitly denied for this topic. */
				return MOSQ_ERR_ACL_DENIED;
			}
			if(ed->access & acl_root->access){
				/* And access is allowed. */
				return MOSQ_ERR_SUCCESS;
			}
		}
		acl_root = acl_root->next;
	}

	acl_root = data->acl_patterns;

	if(acl_root){
		/* We are using pattern based acls. Check whether the username or
		 * client id contains a + or # and if so deny access.
		 *
		 * Without this, a malicious client may configure its username/client
		 * id to bypass ACL checks (or have a username/client id that cannot
		 * publish or receive messages to its own place in the hierarchy).
		 */
		if(username && strpbrk(username, "+#")){
			mosquitto_log_printf(MOSQ_LOG_NOTICE, "ACL denying access to client with dangerous username \"%s\"", username);
			return MOSQ_ERR_ACL_DENIED;
		}

		if(clientid && strpbrk(clientid, "+#")){
			mosquitto_log_printf(MOSQ_LOG_NOTICE, "ACL denying access to client with dangerous client id \"%s\"", clientid);
			return MOSQ_ERR_ACL_DENIED;
		}
	}

	/* Loop through all pattern ACLs. ACL denial patterns are iterated over first. */
	if(!clientid){
		return MOSQ_ERR_ACL_DENIED;
	}

	while(acl_root){
		if(acl_root->ucount && !username){
			acl_root = acl_root->next;
			continue;
		}

		if(mosquitto_topic_matches_sub_with_pattern(acl_root->topic, ed->topic, clientid, username, &result)){
			return MOSQ_ERR_ACL_DENIED;
		}
		if(result){
			if(acl_root->access == MOSQ_ACL_NONE){
				/* Access was explicitly denied for this topic pattern. */
				return MOSQ_ERR_ACL_DENIED;
			}
			if(ed->access & acl_root->access){
				/* And access is allowed. */
				return MOSQ_ERR_SUCCESS;
			}
		}

		acl_root = acl_root->next;
	}

	return MOSQ_ERR_ACL_DENIED;
}
