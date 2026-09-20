// _netname6 @ 0x100245410
const char *__fastcall netname6(sockaddr *a1, _BYTE *a2)
{
  _BYTE *v3; // x8
  __int64 v4; // x10
  int v5; // w9
  unsigned int v6; // w11
  int v7; // w21
  char *v8; // x20
  size_t v9; // x0

  v3 = a2 + 8;
  if ( !a2 )
  {
    v7 = 128;
    goto LABEL_35;
  }
  if ( !*a2 )
    goto LABEL_30;
  v4 = 0;
  v5 = 0;
  v7 = 0;
  do
  {
    v6 = (unsigned __int8)v3[v4];
    if ( v6 <= 0xEF )
    {
      if ( (unsigned __int8)v3[v4] > 0xBFu )
      {
        if ( v6 == 192 )
        {
          v7 += 2;
          goto LABEL_26;
        }
        if ( v6 == 224 )
        {
          v7 += 3;
          goto LABEL_26;
        }
      }
      else
      {
        if ( !v3[v4] )
          goto LABEL_26;
        if ( v6 == 128 )
        {
          ++v7;
          goto LABEL_26;
        }
      }
    }
    else if ( (unsigned __int8)v3[v4] <= 0xFBu )
    {
      if ( v6 == 240 )
      {
        v7 += 4;
        goto LABEL_26;
      }
      if ( v6 == 248 )
      {
        v7 += 5;
        goto LABEL_26;
      }
    }
    else
    {
      switch ( v6 )
      {
        case 0xFCu:
          v7 += 6;
          goto LABEL_26;
        case 0xFEu:
          v7 += 7;
          goto LABEL_26;
        case 0xFFu:
          v7 += 8;
          goto LABEL_26;
      }
    }
    ++v5;
LABEL_26:
    ++v4;
  }
  while ( v4 != 16 );
  if ( v5 )
    fwrite("illegal prefixlen\n", 0x12u, 1u, __stderrp);
  if ( v7 )
  {
LABEL_35:
    v8 = byte_100801AED;
    getnameinfo(a1, a1->sa_len, byte_100801AED, 0x100u, 0, 0, 34);
    v9 = strlen(byte_100801AED);
    snprintf(&byte_100801AED[v9], 256 - v9, "/%d", v7);
  }
  else
  {
LABEL_30:
    if ( *(_DWORD *)&a1->sa_data[6]
      || *(_DWORD *)&a1->sa_data[10]
      || *(_DWORD *)&a1[1].sa_len
      || *(_DWORD *)&a1[1].sa_data[2] )
    {
      v7 = 0;
      goto LABEL_35;
    }
    return "default";
  }
  return v8;
}
