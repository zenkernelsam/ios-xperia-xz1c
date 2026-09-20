// _tcp_rexmit_fast @ 0x100446acc
__int64 __fastcall tcp_rexmit_fast(__int64 result)
{
  _WORD *v1; // x19
  unsigned int v2; // w11
  unsigned int v3; // w9
  int v4; // w8

  if ( *(_QWORD *)(result + 176) )
  {
    v1 = (_WORD *)result;
    if ( (*(_WORD *)(result + 82) & 4) == 0 )
    {
      result = tcp_rexmit(result);
      if ( !(_DWORD)result )
      {
        if ( (unsigned __int16)v1[64] >= (unsigned int)(unsigned __int16)v1[76] )
          v2 = (unsigned __int16)v1[76];
        else
          v2 = (unsigned __int16)v1[64];
        v3 = v2 >> 1;
        v1[65] = v2 >> 1;
        v4 = (unsigned __int16)v1[53];
        if ( 2 * v4 > v2 >> 1 )
        {
          v1[65] = 2 * v4;
          LOWORD(v3) = 2 * v4;
        }
        v1[64] = v3 + 3 * v4;
        v1[41] |= 4u;
        v1[52] = 0;
      }
    }
  }
  return result;
}
