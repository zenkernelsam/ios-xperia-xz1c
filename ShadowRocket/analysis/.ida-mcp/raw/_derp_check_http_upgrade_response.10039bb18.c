// _derp_check_http_upgrade_response @ 0x10039bb18
__int64 __fastcall derp_check_http_upgrade_response(__int64 a1, unsigned __int64 a2, _QWORD *a3)
{
  __int64 v3; // x8
  bool v5; // zf
  bool v6; // zf

  if ( a2 < 4 )
    return 0;
  v3 = 0;
  while ( *(_BYTE *)(a1 + v3) != 13
       || *(_BYTE *)(a1 + v3 + 1) != 10
       || *(_BYTE *)(a1 + v3 + 2) != 13
       || *(_BYTE *)(a1 + v3 + 3) != 10 )
  {
    if ( a2 - 3 == ++v3 )
      return 0;
  }
  *a3 = v3 + 4;
  if ( a2 >= 0xC
    && (*(_QWORD *)a1 == 0x312E312F50545448LL ? (v5 = *(_DWORD *)(a1 + 8) == 825241888) : (v5 = 0),
        v5 || (*(_QWORD *)a1 == 0x302E312F50545448LL ? (v6 = *(unsigned int *)(a1 + 8) == 825241888) : (v6 = 0), v6)) )
  {
    return 1;
  }
  else
  {
    return 0;
  }
}
