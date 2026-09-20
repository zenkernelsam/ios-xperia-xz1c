// _disco_get_sender_key @ 0x10039c0e0
__int64 __fastcall disco_get_sender_key(__int64 a1, unsigned __int64 a2, _OWORD *a3)
{
  __int128 v5; // q1

  if ( a2 < 0x4E )
    return 0;
  if ( *(_DWORD *)a1 != -1611639980 || *(unsigned __int16 *)(a1 + 4) != 44178 )
    return 0;
  v5 = *(_OWORD *)(a1 + 22);
  *a3 = *(_OWORD *)(a1 + 6);
  a3[1] = v5;
  return 1;
}
