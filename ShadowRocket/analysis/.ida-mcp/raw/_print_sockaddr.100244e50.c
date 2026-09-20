// _print_sockaddr @ 0x100244e50
void __fastcall print_sockaddr(void *a1, unsigned __int8 *a2, __int64 a3, char a4, __int64 a5)
{
  id v9; // x19
  int v10; // w8
  __int64 v11; // x0
  __int64 v12; // x1
  char *v13; // x22
  __int64 v14; // x24
  __int64 v15; // x25
  const char *v16; // x8
  int v17; // w9
  unsigned __int64 v18; // x23
  int v19; // w0
  unsigned __int64 v20; // x24
  __int64 v21; // x25
  unsigned __int8 *v22; // x28
  unsigned __int8 *v23; // x22
  char *v24; // x0
  unsigned __int8 v25; // w10
  __int64 v27; // [xsp+8h] [xbp-F8h]
  char __str[8]; // [xsp+20h] [xbp-E0h] BYREF
  __int128 v29; // [xsp+28h] [xbp-D8h]
  int v30; // [xsp+38h] [xbp-C8h]
  __int64 v31; // [xsp+A0h] [xbp-60h] BYREF

  v9 = objc_retain(a1);
  v10 = a2[1];
  if ( v10 == 30 )
  {
    v17 = a2[8];
    if ( v17 == 255 )
    {
      v25 = a2[9];
      if ( (v25 & 0xF) != 1 && ((v25 & 0xF0) == 0x30 || (v25 & 0xF) != 2) )
      {
LABEL_42:
        if ( (a4 & 4) == 0 )
        {
LABEL_43:
          v24 = (char *)netname6((sockaddr *)a2);
          goto LABEL_49;
        }
LABEL_45:
        *(_QWORD *)__str = 7708;
        v29 = *(_OWORD *)(a2 + 8);
        v30 = *((_DWORD *)a2 + 6);
        v13 = byte_100801BED;
        getnameinfo((const sockaddr *)__str, 0x1Cu, byte_100801BED, 0x100u, 0, 0, 34);
        if ( (a5 & 0x80000000) == 0 )
          goto LABEL_32;
        goto LABEL_50;
      }
    }
    else if ( v17 != 254 || (a2[9] & 0xC0) != 0x80 )
    {
      goto LABEL_42;
    }
    *((_DWORD *)a2 + 6) = bswap32(*((unsigned __int16 *)a2 + 5)) >> 16;
    *((_WORD *)a2 + 5) = 0;
    if ( (a4 & 4) == 0 )
      goto LABEL_43;
    goto LABEL_45;
  }
  if ( v10 == 18 )
  {
    if ( !a2[5] && !a2[6] && !a2[7] )
    {
      v13 = __str;
      snprintf(__str, 0x80u, "link#%d");
LABEL_35:
      if ( (a5 & 0x80000000) == 0 )
        goto LABEL_32;
      goto LABEL_50;
    }
    if ( a2[4] == 6 )
    {
      v13 = __str;
      if ( a2[6] )
      {
        v14 = 0;
        v15 = (__int64)&a2[a2[5] + 8];
        v16 = "";
        do
        {
          v13 += snprintf(v13, (char *)&v31 - v13, "%s%x", v16, *(unsigned __int8 *)(v15 + v14++));
          v16 = ":";
        }
        while ( (unsigned int)v14 < a2[6] );
        v13 = __str;
        if ( (a5 & 0x80000000) == 0 )
          goto LABEL_32;
        goto LABEL_50;
      }
      goto LABEL_31;
    }
    v24 = link_ntoa((const sockaddr_dl *)a2);
LABEL_49:
    v13 = v24;
    if ( (a5 & 0x80000000) == 0 )
      goto LABEL_32;
    goto LABEL_50;
  }
  if ( v10 != 2 )
  {
    v18 = *a2;
    v13 = __str;
    v19 = snprintf(__str, 0x80u, "(%d)", a2[1]);
    if ( v18 >= 3 && v19 <= 121 )
    {
      v20 = (unsigned __int64)&a2[v18];
      v21 = v19;
      v22 = a2 + 2;
      do
      {
        v23 = v22 + 1;
        v21 += snprintf(&__str[v21], 128 - v21, " %02x", *v22);
        if ( (unsigned __int64)(v22 + 1) < v20 )
        {
          v23 = v22 + 2;
          v21 += snprintf(&__str[v21], 128 - v21, "%02x", v22[1]);
        }
        v22 = v23;
        v13 = __str;
      }
      while ( (unsigned __int64)v22 < v20 && v21 < 122 );
    }
LABEL_31:
    if ( (a5 & 0x80000000) == 0 )
      goto LABEL_32;
LABEL_50:
    objc_msgSend(v9, "appendFormat:", CFSTR("%s "), v13, v27);
    goto LABEL_51;
  }
  v11 = *((unsigned int *)a2 + 1);
  if ( a3 && !(_DWORD)v11 && (!*(_DWORD *)(a3 + 4) || !*(_BYTE *)a3) )
  {
    v13 = "default";
    if ( (a5 & 0x80000000) == 0 )
      goto LABEL_32;
    goto LABEL_50;
  }
  if ( (a4 & 4) != 0 )
  {
    v13 = byte_1008018ED;
    snprintf(byte_1008018ED, 0x100u, "%u.%u.%u.%u");
    goto LABEL_35;
  }
  if ( a3 )
    v12 = bswap32(*(_DWORD *)(a3 + 4));
  else
    v12 = 0;
  netname(v11, v12);
  v13 = (char *)&unk_1008019ED;
  if ( (a5 & 0x80000000) != 0 )
    goto LABEL_50;
LABEL_32:
  objc_msgSend(v9, "appendFormat:", CFSTR("%-*s "), a5, v13);
LABEL_51:
  objc_release(v9);
}
