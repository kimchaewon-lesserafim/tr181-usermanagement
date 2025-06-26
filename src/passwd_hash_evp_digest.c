/****************************************************************************
**
** SPDX-License-Identifier: BSD-2-Clause-Patent
**
** SPDX-FileCopyrightText: Copyright (c) 2024 SoftAtHome
**
** Redistribution and use in source and binary forms, with or
** without modification, are permitted provided that the following
** conditions are met:
**
** 1. Redistributions of source code must retain the above copyright
** notice, this list of conditions and the following disclaimer.
**
** 2. Redistributions in binary form must reproduce the above
** copyright notice, this list of conditions and the following
** disclaimer in the documentation and/or other materials provided
** with the distribution.
**
** Subject to the terms and conditions of this license, each
** copyright holder and contributor hereby grants to those receiving
** rights under this license a perpetual, worldwide, non-exclusive,
** no-charge, royalty-free, irrevocable (except for failure to
** satisfy the conditions of this license) patent license to make,
** have made, use, offer to sell, sell, import, and otherwise
** transfer this software, where such license applies only to those
** patent claims, already acquired or hereafter acquired, licensable
** by such copyright holder or contributor that are necessarily
** infringed by:
**
** (a) their Contribution(s) (the licensed copyrights of copyright
** holders and non-copyrightable additions of contributors, in
** source or binary form) alone; or
**
** (b) combination of their Contribution(s) with the work of
** authorship to which such Contribution(s) was added by such
** copyright holder or contributor, if, at the time the Contribution
** is added, such addition causes such combination to be necessarily
** infringed. The patent license shall not apply to any other
** combinations which include the Contribution.
**
** Except as expressly stated above, no rights or licenses from any
** copyright holder or contributor is granted under this license,
** whether expressly, by implication, estoppel or otherwise.
**
** DISCLAIMER
**
** THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND
** CONTRIBUTORS "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES,
** INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
** DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT HOLDERS OR
** CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
** LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF
** USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
** AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
** LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
** ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
** POSSIBILITY OF SUCH DAMAGE.
**
****************************************************************************/

#include <string.h>
#include <amxc/amxc_macros.h>

#include <openssl/md5.h>
#include <openssl/sha.h>
#include <openssl/evp.h>

#include "usermanagement.h"
#include "passwd_hash.h"
#include "passwd_hash_evp_digest.h"

#define ME "evp_digest"

static char* generate_evp_digest_md5(const char* password) {
    char base[strlen(password) + 1];
    unsigned char md5[MD5_DIGEST_LENGTH];
    char* hashed = NULL;

    snprintf(base, strlen(password) + 1, "%s", password);

    when_true_trace(EVP_Digest(base, strlen(base), md5, NULL, EVP_md5(), NULL) == 0, exit, ERROR, "unable to hash password");

    hashed = calloc((2 * MD5_DIGEST_LENGTH) + 1, sizeof(char));
    when_null_trace(hashed, exit, ERROR, "Cannot allocate memory to stored hashed password");

    /* convert to hex */
    int i;
    for(i = 0; i < MD5_DIGEST_LENGTH; i++) {
        snprintf(hashed + (i * 2), 3, "%02x", md5[i]);
    }

exit:
    return hashed;
}

static char* generate_evp_digest_sha256(const char* password, const char* salt) {
    char base[SALT_LENGTH + strlen(password) + 2];
    unsigned char sha[SHA256_DIGEST_LENGTH];
    char* hashed = NULL;

    when_null_trace(salt, exit, ERROR, "No salt provided");

    snprintf(base, SALT_LENGTH + strlen(password) + 2, "%s|%s", salt, password);

    when_true_trace(EVP_Digest(base, strlen(base), sha, NULL, EVP_sha256(), NULL) == 0, exit, ERROR, "unable to hash password");

    hashed = calloc((2 * SHA256_DIGEST_LENGTH) + 1, sizeof(char));
    when_null_trace(hashed, exit, ERROR, "Cannot allocate memory to stored hashed password");

    /* convert to hex */
    int i;
    for(i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        snprintf(hashed + (i * 2), 3, "%02x", sha[i]);
    }

exit:
    return hashed;
}

static char* generate_evp_digest_sha512(const char* password, const char* salt) {
    char base[SALT_LENGTH + strlen(password) + 2];
    unsigned char sha[SHA512_DIGEST_LENGTH];
    char* hashed = NULL;

    when_null_trace(salt, exit, ERROR, "No salt provided");

    snprintf(base, SALT_LENGTH + strlen(password) + 2, "%s|%s", salt, password);

    when_true_trace(EVP_Digest(base, strlen(base), sha, NULL, EVP_sha512(), NULL) == 0, exit, ERROR, "unable to hash password");

    hashed = calloc((2 * SHA512_DIGEST_LENGTH) + 1, sizeof(char));
    when_null_trace(hashed, exit, ERROR, "Cannot allocate memory to stored hashed password");

    /* convert to hex */
    int i;
    for(i = 0; i < SHA512_DIGEST_LENGTH; i++) {
        snprintf(hashed + (i * 2), 3, "%02x", sha[i]);
    }

exit:
    return hashed;
}

char* compute_password_hash_evp_digest(UNUSED const char* const username, const char* const algo, const char* const salt, const char* const password) {
    char* digest = NULL;
    char* hash = NULL;
    if(strcmp(algo, "1") == 0) {
        digest = generate_evp_digest_md5(password);
    } else if(strcmp(algo, "5") == 0) {
        digest = generate_evp_digest_sha256(password, salt);
    } else if(strcmp(algo, "6") == 0) {
        digest = generate_evp_digest_sha512(password, salt);
    } else {
        SAH_TRACEZ_ERROR(ME, "Invalid hash algorithm : %s", algo);
        goto exit;
    }

    when_null_trace(digest, exit, ERROR, "Failed to hash password of %s. Locking password!", username);

    hash = calloc(HASH_ALGORITHM_LENGTH + SALT_LENGTH + strlen(digest), sizeof(char));
    when_null_trace(hash, exit, ERROR, "Cannot allocate memory to store formatted password");

    snprintf(hash, HASH_ALGORITHM_LENGTH + SALT_LENGTH + strlen(digest), "$%s$%s$%s", algo, salt, digest);

exit:
    if(digest != NULL) {
        free(digest);
    }
    return hash;
}
