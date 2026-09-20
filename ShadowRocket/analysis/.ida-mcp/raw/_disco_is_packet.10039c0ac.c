// _disco_is_packet @ 0x10039c0ac
bool __fastcall disco_is_packet(__int64 a1, unsigned __int64 a2)
{
  if ( a2 < 0x4E )
    return 0;
  return *(_DWORD *)a1 == -1611639980 && *(unsigned __int16 *)(a1 + 4) == 44178;
}
