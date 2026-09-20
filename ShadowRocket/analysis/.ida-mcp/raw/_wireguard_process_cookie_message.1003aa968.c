// _wireguard_process_cookie_message @ 0x1003aa968
__int64 __fastcall wireguard_process_cookie_message(__int64 a1, __int64 a2)
{
  __int64 result; // x0
  __int128 v4; // [xsp+8h] [xbp-28h] BYREF

  if ( *(_BYTE *)(a1 + 1016) != 1 )
    return 0;
  result = xchacha20poly1305_decrypt(&v4, a2 + 32, 32, a1 + 1017, 16, a2 + 8, a1 + 1033);
  if ( (_DWORD)result )
  {
    *(_OWORD *)(a1 + 1000) = v4;
    *(_QWORD *)(a1 + 992) = wireguard_sys_now();
    *(_BYTE *)(a1 + 1016) = 0;
    return 1;
  }
  return result;
}
