// __ZN6snappy21GetUncompressedLengthEPKcmPm @ 0x1004b6700
__int64 __fastcall snappy::GetUncompressedLength(snappy *this, __int64 a2, _QWORD *a3, unsigned __int64 *a4)
{
  unsigned int v4; // w8
  int v6; // w9
  int v7; // w9
  int v8; // w9
  unsigned int v9; // w9

  if ( a2 >= 1 )
  {
    v4 = *(_BYTE *)this & 0x7F;
    if ( (*(_BYTE *)this & 0x80) == 0 )
    {
LABEL_3:
      *a3 = v4;
      return 1;
    }
    if ( a2 != 1 )
    {
      v6 = *((char *)this + 1);
      v4 = *(_BYTE *)this & 0x7F | ((v6 & 0x7F) << 7);
      if ( (v6 & 0x80000000) == 0 )
        goto LABEL_3;
      if ( (unsigned __int64)a2 >= 3 )
      {
        v7 = *((char *)this + 2);
        v4 = v4 & 0xFFE03FFF | ((v7 & 0x7F) << 14);
        if ( (v7 & 0x80000000) == 0 )
          goto LABEL_3;
        if ( a2 != 3 )
        {
          v8 = *((char *)this + 3);
          v4 = v4 & 0xF01FFFFF | ((v8 & 0x7F) << 21);
          if ( (v8 & 0x80000000) == 0 )
            goto LABEL_3;
          if ( (unsigned __int64)a2 >= 5 )
          {
            v9 = *((unsigned __int8 *)this + 4);
            if ( v9 <= 0xF )
            {
              v4 |= v9 << 28;
              goto LABEL_3;
            }
          }
        }
      }
    }
  }
  return 0;
}
