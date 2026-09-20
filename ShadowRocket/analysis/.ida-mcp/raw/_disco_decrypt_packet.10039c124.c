// _disco_decrypt_packet @ 0x10039c124
__int64 __fastcall disco_decrypt_packet(__int64 a1, unsigned __int64 a2, __int64 a3, _BYTE *a4, unsigned __int64 *a5)
{
  unsigned __int64 v5; // x20
  __int64 result; // x0

  v5 = a2 - 78;
  if ( a2 < 0x4E )
    return 0;
  if ( *(_DWORD *)a1 != -1611639980 || *(unsigned __int16 *)(a1 + 4) != 44178 )
    return 0;
  result = wireguard_xsalsa20poly1305_decrypt(a4, (int8x16_t *)(a1 + 62), a2 - 62, a1 + 38, a3);
  if ( (_DWORD)result )
  {
    *a5 = v5;
    return 1;
  }
  return result;
}
