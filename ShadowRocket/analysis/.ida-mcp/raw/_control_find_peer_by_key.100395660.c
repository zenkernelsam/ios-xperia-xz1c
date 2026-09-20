// _control_find_peer_by_key @ 0x100395660
_QWORD *__fastcall control_find_peer_by_key(__int64 a1, _QWORD *a2)
{
  _QWORD *result; // x0
  __int64 v4; // x9
  bool v5; // zf
  bool v6; // zf

  result = 0;
  if ( a1 && a2 )
  {
    if ( *(_BYTE *)(a1 + 128040) == 1 && (v4 = *(unsigned int *)(a1 + 64264), (int)v4 >= 1) )
    {
      for ( result = (_QWORD *)(a1 + 1800); ; result += 122 )
      {
        v5 = result[9] == *a2 && result[10] == a2[1];
        v6 = v5 && result[11] == a2[2];
        if ( v6 && result[12] == a2[3] )
          break;
        if ( !--v4 )
          return 0;
      }
    }
    else
    {
      return 0;
    }
  }
  return result;
}
