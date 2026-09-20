// -[GCDAsyncUdpSocket convertIntefaceDescription:port:intoAddress4:address6:] @ 0x100224f0c
void __cdecl -[GCDAsyncUdpSocket convertIntefaceDescription:port:intoAddress4:address6:](
        GCDAsyncUdpSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5,
        id *a6)
{
  unsigned int v8; // w25
  id v9; // x0
  void *v10; // x19
  const in6_addr *v11; // x8
  NSData *v12; // x22
  NSData *v13; // x24
  NSData *v14; // x0
  NSData *v15; // x0
  const char *v16; // x23
  ifaddrs *v17; // x26
  __int16 v18; // w25
  sockaddr *v19; // x28
  sockaddr *ifa_addr; // x24
  _BYTE *v21; // x2
  __int128 v22; // q0
  _BYTE *v23; // x2
  __int128 v24; // q0
  ifaddrs *v25; // x0
  ifaddrs *v26; // [xsp+8h] [xbp-B8h] BYREF
  _BYTE v27[28]; // [xsp+10h] [xbp-B0h] BYREF
  _OWORD __s1[3]; // [xsp+30h] [xbp-90h] BYREF

  v8 = a4;
  v9 = objc_retain(a3);
  v10 = v9;
  if ( !v9 )
  {
    *(_QWORD *)&v27[8] = 0;
    *(_WORD *)v27 = 528;
    *(_WORD *)&v27[2] = __rev16(v8);
    *(_DWORD *)&v27[4] = 0;
    memset((char *)__s1 + 4, 0, 24);
    LOWORD(__s1[0]) = 7708;
    WORD1(__s1[0]) = *(_WORD *)&v27[2];
    v11 = &in6addr_any;
    goto LABEL_6;
  }
  if ( ((unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("localhost")) & 1) != 0
    || (unsigned int)objc_msgSend(v10, "isEqualToString:", CFSTR("loopback")) )
  {
    *(_QWORD *)&v27[8] = 0;
    *(_WORD *)v27 = 528;
    *(_WORD *)&v27[2] = __rev16(v8);
    *(_DWORD *)&v27[4] = 16777343;
    memset((char *)__s1 + 4, 0, 24);
    LOWORD(__s1[0]) = 7708;
    WORD1(__s1[0]) = *(_WORD *)&v27[2];
    v11 = &in6addr_loopback;
LABEL_6:
    *(in6_addr *)((char *)__s1 + 8) = *v11;
    v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v27, 16));
    v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", __s1, 28));
    goto LABEL_7;
  }
  v16 = (const char *)objc_msgSend(objc_retainAutorelease(v10), "UTF8String");
  if ( getifaddrs(&v26) )
  {
    v13 = 0;
    v12 = 0;
    goto LABEL_7;
  }
  v17 = v26;
  if ( v26 )
  {
    v12 = 0;
    v13 = 0;
    v18 = __rev16(v8);
    while ( 1 )
    {
      if ( v12 || (v19 = v17->ifa_addr, v19->sa_family != 2) )
      {
        if ( !v13 )
        {
          ifa_addr = v17->ifa_addr;
          if ( ifa_addr->sa_family == 30 )
          {
            if ( !strcmp(v17->ifa_name, v16) )
            {
              v22 = *(_OWORD *)&ifa_addr->sa_data[10];
              __s1[0] = *ifa_addr;
              *(_OWORD *)((char *)__s1 + 12) = v22;
              WORD1(__s1[0]) = v18;
              v23 = __s1;
LABEL_33:
              v13 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v23, 28));
              goto LABEL_34;
            }
            if ( inet_ntop(30, &ifa_addr->sa_data[6], (char *)__s1, 0x2Eu) && !strcmp((const char *)__s1, v16) )
            {
              v24 = *(_OWORD *)&ifa_addr->sa_data[10];
              *(sockaddr *)v27 = *ifa_addr;
              *(_OWORD *)&v27[12] = v24;
              *(_WORD *)&v27[2] = v18;
              v23 = v27;
              goto LABEL_33;
            }
          }
          v13 = 0;
        }
      }
      else
      {
        if ( !strcmp(v17->ifa_name, v16) )
        {
          __s1[0] = *v19;
          WORD1(__s1[0]) = v18;
          v21 = __s1;
LABEL_31:
          v12 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v21, 16));
          goto LABEL_34;
        }
        if ( inet_ntop(2, &v19->sa_data[2], (char *)__s1, 0x10u) && !strcmp((const char *)__s1, v16) )
        {
          *(sockaddr *)v27 = *v19;
          *(_WORD *)&v27[2] = v18;
          v21 = v27;
          goto LABEL_31;
        }
        v12 = 0;
      }
LABEL_34:
      v17 = v17->ifa_next;
      if ( !v17 )
      {
        v25 = v26;
        goto LABEL_37;
      }
    }
  }
  v25 = 0;
  v13 = 0;
  v12 = 0;
LABEL_37:
  freeifaddrs(v25);
LABEL_7:
  if ( a5 )
  {
    v14 = objc_retainAutorelease(v12);
    *a5 = v12;
  }
  if ( a6 )
  {
    v15 = objc_retainAutorelease(v13);
    *a6 = v13;
  }
  objc_release(v13);
  objc_release(v12);
  objc_release(v10);
}
