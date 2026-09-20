// _ip6_output_if @ 0x10043ec60
__int64 __fastcall ip6_output_if(
        __int64 a1,
        _DWORD *a2,
        unsigned int *a3,
        __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7)
{
  _DWORD *v9; // x0

  if ( !a2 )
    return ip6_output_if_src(a1);
  if ( !a3 )
    return ip6_output_if_src(a1);
  if ( *a2 )
    return ip6_output_if_src(a1);
  if ( a2[1] )
    return ip6_output_if_src(a1);
  if ( a2[2] )
    return ip6_output_if_src(a1);
  if ( a2[3] )
    return ip6_output_if_src(a1);
  v9 = ip6_select_source_address(a7, a3);
  if ( v9 && (*v9 || v9[1] || v9[2] || v9[3]) )
    return ip6_output_if_src(a1);
  else
    return 4294967292LL;
}
