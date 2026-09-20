// _auth_aes128_sha1_new_obfs @ 0x10049b67c
__int64 auth_aes128_sha1_new_obfs()
{
  __int64 v0; // x19
  _QWORD *v1; // x0

  v0 = new_obfs();
  v1 = malloc(0x50u);
  *(_QWORD *)(v0 + 72) = v1;
  v1[2] = 0;
  *((_DWORD *)v1 + 2) = 0;
  *v1 = 0;
  v1[3] = 0x100000001LL;
  *((_DWORD *)v1 + 13) = 0;
  v1[7] = ss_sha1_hmac_with_key;
  v1[8] = ss_sha1_hash_func;
  *((_DWORD *)v1 + 18) = 20;
  v1[4] = "auth_aes128_sha1";
  v1[5] = 0;
  return v0;
}
