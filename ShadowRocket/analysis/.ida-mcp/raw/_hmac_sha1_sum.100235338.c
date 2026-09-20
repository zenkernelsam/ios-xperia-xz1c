// _hmac_sha1_sum @ 0x100235338
__int64 __fastcall hmac_sha1_sum(_OWORD *a1, unsigned __int8 *md)
{
  __int128 v4; // q1
  __int128 v5; // q1
  __int128 v6; // q1
  CC_SHA1_CTX v8; // [xsp+0h] [xbp-70h] BYREF

  v4 = a1[3];
  *(_OWORD *)&v8.data[1] = a1[2];
  *(_OWORD *)&v8.data[5] = v4;
  v5 = a1[5];
  *(_OWORD *)&v8.data[9] = a1[4];
  *(_OWORD *)&v8.data[13] = v5;
  v6 = a1[1];
  *(_OWORD *)&v8.h0 = *a1;
  *(_OWORD *)&v8.h4 = v6;
  CC_SHA1_Final(md, &v8);
  CC_SHA1_Init(&v8);
  CC_SHA1_Update(&v8, a1 + 6, 0x40u);
  CC_SHA1_Update(&v8, md, 0x14u);
  return CC_SHA1_Final(md, &v8);
}
