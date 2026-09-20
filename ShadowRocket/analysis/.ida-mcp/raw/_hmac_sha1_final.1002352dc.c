// _hmac_sha1_final @ 0x1002352dc
__int64 __fastcall hmac_sha1_final(CC_SHA1_CTX *c, unsigned __int8 *md)
{
  CC_SHA1_Final(md, c);
  CC_SHA1_Init(c);
  CC_SHA1_Update(c, &c[1], 0x40u);
  CC_SHA1_Update(c, md, 0x14u);
  return CC_SHA1_Final(md, c);
}
