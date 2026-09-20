// _ssh_session_flush @ 0x100402010 size=0xac
__int64 __fastcall ssh_session_flush(_QWORD *a1)
{
  __int64 result; // x0
  __int64 v3; // x21
  __int64 v4; // x22

  if ( !a1 )
    return 0xFFFFFFFFLL;
  result = sub_1004020BC(a1);
  if ( !(_DWORD)result )
  {
    result = sub_100402188(a1);
    if ( !(_DWORD)result )
    {
      result = sub_1004020BC(a1);
      if ( !(_DWORD)result )
      {
        if ( a1[24850] )
        {
          v3 = 0;
          v4 = a1[24851];
          while ( 1 )
          {
            if ( *(_BYTE *)(a1[24849] + v3) )
            {
              result = sub_100404F78((int)a1);
              if ( (_DWORD)result )
                break;
            }
            if ( (unsigned __int64)++v3 >> v4 )
              goto LABEL_10;
          }
        }
        else
        {
LABEL_10:
          result = sub_100402188(a1);
          if ( !(_DWORD)result )
            return sub_1004020BC(a1);
        }
      }
    }
  }
  return result;
}