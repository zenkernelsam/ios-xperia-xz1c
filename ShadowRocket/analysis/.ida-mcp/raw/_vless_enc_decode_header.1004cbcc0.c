// _vless_enc_decode_header @ 0x1004cbcc0
__int64 __fastcall vless_enc_decode_header(__int64 a1, unsigned int *a2)
{
  unsigned int v2; // w8

  if ( *(_BYTE *)a1 != 23 || *(_BYTE *)(a1 + 1) != 3 )
    return 4294967286LL;
  v2 = __rev16(*(unsigned __int16 *)(a1 + 3));
  if ( *(_BYTE *)(a1 + 2) != 3 || v2 - 17001 < 0xFFFFBDA8 )
    return 4294967286LL;
  *a2 = v2;
  return 0;
}
