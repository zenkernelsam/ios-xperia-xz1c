// _jvp_utf8_next @ 0x1003cef18
_BYTE *__fastcall jvp_utf8_next(_BYTE *a1, _BYTE *a2, int *a3)
{
  int v3; // w9
  __int64 v4; // x8
  int v6; // w10
  __int64 v7; // x11
  __int64 v8; // x12

  if ( a1 > a2 )
    sub_1005248A4();
  if ( a1 != a2 )
  {
    v3 = (char)*a1;
    if ( v3 < 0 )
    {
      v4 = byte_10060F4C4[(unsigned __int8)*a1];
      if ( (unsigned int)(v4 - 255) >= 0xFFFFFF02 )
      {
        if ( &a1[v4] <= a2 )
        {
          v6 = (unsigned __int8)(*a1 & byte_10060F5C4[(unsigned __int8)*a1]);
          if ( (unsigned int)v4 >= 2 )
          {
            v7 = 1;
            while ( 1 )
            {
              v8 = (unsigned __int8)a1[v7];
              if ( byte_10060F4C4[v8] != 255 )
                break;
              v6 = v8 & 0x3F | (v6 << 6);
              if ( v4 == ++v7 )
                goto LABEL_17;
            }
            v6 = -1;
            LODWORD(v4) = v7;
          }
LABEL_17:
          if ( v6 < dword_10060F4B0[(unsigned int)v4] )
            v3 = -1;
          else
            v3 = v6;
          if ( (unsigned int)v3 >> 11 == 27 )
            v3 = -1;
          if ( v3 >= 1114112 )
            v3 = -1;
        }
        else
        {
          LODWORD(v4) = (_DWORD)a2 - (_DWORD)a1;
          v3 = -1;
        }
        if ( (int)v4 <= 0 )
          sub_10052487C();
        goto LABEL_7;
      }
      v3 = -1;
    }
    LODWORD(v4) = 1;
LABEL_7:
    *a3 = v3;
    return &a1[(unsigned int)v4];
  }
  return 0;
}
