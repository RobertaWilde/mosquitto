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
#ifndef ACL_FILE_H
#define ACL_FILE_H

#include <stdbool.h>
#include <stddef.h>
#include <uthash.h>

struct mosquitto;

struct acl__entry {
	struct acl__entry *next, *prev;
	char *topic;
	int access;
	int ucount;
	int ccount;
};

struct acl__topic_entry {
	struct acl__topic_entry *next;
	char *filter;
	bool wildcard;
};

/* Index for the wildcard part of an allowed topic filter. The referenced
 * topic entry owns the filter string. */
struct acl__wildcard_cover {
	struct acl__wildcard_cover *next;
	struct acl__topic_entry *topic;
	size_t literal_prefix_len;
	bool has_hash;
};

/* Per-client view of the ACL file. allowed_topics is the effective set of
 * topic filters granted to this client, denied_topics is the set that must
 * not be included in a subscription, and wildcard_coverage indexes the
 * allowed topics that can authorize a wildcard subscription. */
struct acl__client {
	UT_hash_handle hh;
	const struct mosquitto *context;
	char *clientid;
	char *username;
	struct acl__topic_entry *allowed_topics;
	struct acl__wildcard_cover *wildcard_coverage;
	struct acl__topic_entry *denied_topics;
};

struct acl__user {
	UT_hash_handle hh;
	char *username;
	struct acl__entry *acl;
};


struct acl_file_data {
	char *acl_file;
	struct acl__user *acl_users;
	struct acl__user acl_anon;
	struct acl__entry *acl_patterns;
	struct acl__client *acl_clients;
};


int acl_file__parse(struct acl_file_data *data);
int acl_file__check(int event, void *event_data, void *userdata);
int acl_file__disconnect(int event, void *event_data, void *userdata);
int acl_file__reload(int event, void *event_data, void *userdata);
void acl_file__client_cache_cleanup(struct acl_file_data *data);
void acl_file__cleanup(struct acl_file_data *data);

#endif
