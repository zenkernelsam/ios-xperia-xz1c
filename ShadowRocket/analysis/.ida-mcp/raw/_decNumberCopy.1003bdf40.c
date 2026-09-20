// _decNumberCopy @ 0x1003bdf40
__int64 __fastcall decNumberCopy(__int64 result, __int64 *a2)
{
  __int64 v2; // d0
  unsigned int v3; // w9
  _WORD *v4; // x8
  unsigned __int64 v5; // x9
  __int16 *v6; // x10
  __int16 v7; // t1

  if ( (__int64 *)result != a2 )
  {
    *(_BYTE *)(result + 8) = *((_BYTE *)a2 + 8);
    v2 = *a2;
    *(_QWORD *)result = *a2;
    *(_WORD *)(result + 10) = *((_WORD *)a2 + 5);
    if ( (int)v2 >= 4 )
    {
      if ( (unsigned int)v2 >= 0x32 )
      {
        v3 = ((int)v2 + 2) / 3u;
      }
      else
      {
        if ( (unsigned __int64)(unsigned int)v2 - 4 > 0x2D )
          return result;
        v3 = d2utable[(unsigned int)v2];
      }
      v4 = (_WORD *)(result + 12);
      v5 = (unsigned __int64)a2 + 2 * v3 + 10;
      v6 = (__int16 *)a2 + 6;
      do
      {
        v7 = *v6++;
        *v4++ = v7;
      }
      while ( (unsigned __int64)v6 < v5 );
    }
  }
  return result;
}
