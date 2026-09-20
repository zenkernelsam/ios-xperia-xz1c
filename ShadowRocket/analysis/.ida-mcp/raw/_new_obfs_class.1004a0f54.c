// _new_obfs_class @ 0x1004a0f54
char *__fastcall new_obfs_class(char *result)
{
  char *v1; // x19
  int v2; // w19
  __int64 (__fastcall *v3)(__int64, char **, __int64, size_t *); // x8
  __int64 (__fastcall *v4)(); // x9
  __int64 (__fastcall *v5)(); // x19
  __int64 (__fastcall *v6)(__int64, void **, int, size_t *); // x8
  __int64 (*v7)(); // x19
  void *v8; // x8

  if ( !result )
    return result;
  v1 = result;
  if ( !strcmp(result, "origin") || !strcmp(v1, "plain") )
    return 0;
  obfs_init_crc32_table();
  init_shift128plus();
  if ( !strcmp(v1, "http_simple") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = init_data;
    *((_QWORD *)result + 1) = http_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = http_simple_dispose;
    v3 = http_simple_client_encode;
LABEL_21:
    v4 = (__int64 (__fastcall *)())http_simple_client_decode;
LABEL_25:
    *((_QWORD *)result + 7) = v3;
    *((_QWORD *)result + 8) = v4;
    return result;
  }
  if ( !strcmp(v1, "http_post") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = init_data;
    *((_QWORD *)result + 1) = http_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = http_simple_dispose;
    v3 = http_post_client_encode;
    goto LABEL_21;
  }
  if ( !strcmp(v1, "tls1.2_ticket_auth") )
  {
    v5 = tls12_ticket_auth_new_obfs;
LABEL_24:
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = tls12_ticket_auth_init_data;
    *((_QWORD *)result + 1) = v5;
    *((_QWORD *)result + 2) = tls12_ticket_auth_get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = tls12_ticket_auth_dispose;
    v3 = (__int64 (__fastcall *)(__int64, char **, __int64, size_t *))tls12_ticket_auth_client_encode;
    v4 = tls12_ticket_auth_client_decode;
    goto LABEL_25;
  }
  if ( !strcmp(v1, "tls1.2_ticket_fastauth") )
  {
    v5 = tls12_ticket_fastauth_new_obfs;
    goto LABEL_24;
  }
  if ( !strcmp(v1, "verify_simple") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = init_data;
    *((_QWORD *)result + 1) = verify_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = verify_simple_dispose;
    *((_QWORD *)result + 6) = verify_simple_client_pre_encrypt;
    v6 = (__int64 (__fastcall *)(__int64, void **, int, size_t *))verify_simple_client_post_decrypt;
LABEL_32:
    *((_QWORD *)result + 9) = v6;
    return result;
  }
  if ( !strcmp(v1, "auth_simple") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = auth_simple_init_data;
    *((_QWORD *)result + 1) = auth_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = auth_simple_dispose;
    *((_QWORD *)result + 6) = auth_simple_client_pre_encrypt;
    v6 = auth_simple_client_post_decrypt;
    goto LABEL_32;
  }
  if ( !strcmp(v1, "auth_sha1") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = auth_simple_init_data;
    *((_QWORD *)result + 1) = auth_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = auth_simple_dispose;
    *((_QWORD *)result + 6) = auth_sha1_client_pre_encrypt;
    v6 = auth_sha1_client_post_decrypt;
    goto LABEL_32;
  }
  if ( !strcmp(v1, "auth_sha1_v2") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = auth_simple_init_data;
    *((_QWORD *)result + 1) = auth_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = auth_simple_dispose;
    *((_QWORD *)result + 6) = auth_sha1_v2_client_pre_encrypt;
    v6 = auth_sha1_v2_client_post_decrypt;
    goto LABEL_32;
  }
  if ( !strcmp(v1, "auth_sha1_v4") )
  {
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = auth_simple_init_data;
    *((_QWORD *)result + 1) = auth_simple_new_obfs;
    *((_QWORD *)result + 2) = get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = auth_simple_dispose;
    *((_QWORD *)result + 6) = auth_sha1_v4_client_pre_encrypt;
    v6 = auth_sha1_v4_client_post_decrypt;
    goto LABEL_32;
  }
  if ( !strcmp(v1, "auth_aes128_md5") )
  {
    v7 = auth_aes128_md5_new_obfs;
LABEL_35:
    result = (char *)calloc(1u, 0x60u);
    *(_QWORD *)result = auth_simple_init_data;
    *((_QWORD *)result + 1) = v7;
    *((_QWORD *)result + 2) = auth_aes128_sha1_get_overhead;
    *((_QWORD *)result + 4) = set_server_info;
    *((_QWORD *)result + 5) = auth_simple_dispose;
    *((_QWORD *)result + 6) = auth_aes128_sha1_client_pre_encrypt;
    *((_QWORD *)result + 9) = auth_aes128_sha1_client_post_decrypt;
    *((_QWORD *)result + 10) = auth_aes128_sha1_client_udp_pre_encrypt;
    *((_QWORD *)result + 11) = auth_aes128_sha1_client_udp_post_decrypt;
    return result;
  }
  if ( !strcmp(v1, "auth_aes128_sha1") )
  {
    v7 = auth_aes128_sha1_new_obfs;
    goto LABEL_35;
  }
  if ( strlen(v1) != 12 )
    return 0;
  if ( strncmp(v1, "auth_chain_", 0xBu) )
    return 0;
  v2 = (unsigned __int8)v1[11];
  if ( (unsigned int)(v2 - 103) < 0xFFFFFFFA )
    return 0;
  result = (char *)calloc(1u, 0x60u);
  *(_QWORD *)result = auth_chain_a_init_data;
  *((_QWORD *)result + 2) = auth_chain_a_get_overhead;
  *((_QWORD *)result + 9) = auth_chain_a_client_post_decrypt;
  *((_QWORD *)result + 10) = auth_chain_a_client_udp_pre_encrypt;
  *((_QWORD *)result + 11) = auth_chain_a_client_udp_post_decrypt;
  *((_QWORD *)result + 5) = auth_chain_dispose;
  *((_QWORD *)result + 6) = auth_chain_a_client_pre_encrypt;
  if ( v2 > 99 )
  {
    if ( v2 == 100 )
    {
      *((_QWORD *)result + 1) = auth_chain_d_new_obfs;
      v8 = auth_chain_d_set_server_info;
    }
    else if ( v2 == 101 )
    {
      *((_QWORD *)result + 1) = auth_chain_e_new_obfs;
      v8 = auth_chain_e_set_server_info;
    }
    else
    {
      *((_QWORD *)result + 1) = auth_chain_f_new_obfs;
      v8 = auth_chain_f_set_server_info;
    }
  }
  else if ( v2 == 97 )
  {
    *((_QWORD *)result + 1) = auth_chain_a_new_obfs;
    v8 = auth_chain_a_set_server_info;
  }
  else if ( v2 == 98 )
  {
    *((_QWORD *)result + 1) = auth_chain_b_new_obfs;
    v8 = auth_chain_b_set_server_info;
  }
  else
  {
    *((_QWORD *)result + 1) = auth_chain_c_new_obfs;
    v8 = auth_chain_c_set_server_info;
  }
  *((_QWORD *)result + 4) = v8;
  return result;
}
