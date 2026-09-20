// _nd6_find_route @ 0x10044135c
__int64 __fastcall nd6_find_route(__int64 a1)
{
  __int64 v1; // x10
  unsigned __int8 *i; // x11
  __int64 v3; // x8
  int v4; // w0

  v1 = 5;
  for ( i = (unsigned __int8 *)&unk_100B1DB18; ; i += 40 )
  {
    v3 = *((_QWORD *)i + 1);
    if ( v3 )
    {
      if ( *((_DWORD *)i - 4) == *(_DWORD *)a1
        && *((_DWORD *)i - 3) == *(_DWORD *)(a1 + 4)
        && *i == *(unsigned __int8 *)(a1 + 16)
        && (~*(unsigned __int8 *)(v3 + 211) & 5) == 0 )
      {
        break;
      }
    }
    if ( !--v1 )
    {
      v4 = sub_1004413F8(0);
      if ( v4 < 0 )
        return 0;
      else
        return *(_QWORD *)(default_router_list[2 * v4] + 24LL);
    }
  }
  return v3;
}
