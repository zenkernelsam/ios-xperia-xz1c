// -[DLWQuicSocket getInterfaceAddress4:address6:fromDescription:port:] @ 0x100042ecc
void __cdecl -[DLWQuicSocket getInterfaceAddress4:address6:fromDescription:port:](
        DLWQuicSocket *self,
        SEL a2,
        id *a3,
        id *a4,
        id a5,
        unsigned __int16 a6)
{
  unsigned int v6; // w27
  id v9; // x19
  void *v10; // x22
  void *v11; // x24
  id v12; // x23
  void *v13; // x0
  void *v14; // x24
  __int64 v15; // x0
  const in6_addr *v16; // x8
  NSMutableData *v17; // x24
  NSMutableData *v18; // x26
  NSMutableData *v19; // x0
  NSMutableData *v20; // x0
  const char *v21; // x25
  ifaddrs *v22; // x28
  unsigned int v23; // w27
  sockaddr *v24; // x8
  sockaddr *ifa_addr; // x8
  sockaddr v26; // q0
  ifaddrs *v27; // x0
  ifaddrs *v28; // [xsp+8h] [xbp-B8h] BYREF
  _OWORD v29[3]; // [xsp+10h] [xbp-B0h] BYREF
  _BYTE __s1[28]; // [xsp+40h] [xbp-80h] BYREF

  v6 = a6;
  v9 = objc_retain(a5);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "componentsSeparatedByString:", CFSTR(":")));
  if ( objc_msgSend(v10, "count") )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndex:", 0));
    if ( objc_msgSend(v11, "length") )
      v12 = objc_retain(v11);
    else
      v12 = 0;
    objc_release(v11);
  }
  else
  {
    v12 = 0;
  }
  v13 = objc_msgSend(v10, "count");
  if ( !v6 && (unsigned __int64)v13 >= 2 )
  {
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectAtIndex:", 1));
    v15 = strtol((const char *)objc_msgSend(objc_retainAutorelease(v14), "UTF8String"), 0, 10);
    if ( (unsigned __int64)(v15 - 1) >= 0xFFFF )
      v6 = 0;
    else
      v6 = v15;
    objc_release(v14);
  }
  if ( !v12 )
  {
    *(_QWORD *)&__s1[8] = 0;
    *(_WORD *)__s1 = 528;
    *(_WORD *)&__s1[2] = bswap32(v6) >> 16;
    *(_DWORD *)&__s1[4] = 0;
    memset((char *)v29 + 4, 0, 24);
    LOWORD(v29[0]) = 7708;
    WORD1(v29[0]) = *(_WORD *)&__s1[2];
    v16 = &in6addr_any;
    goto LABEL_18;
  }
  if ( ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("localhost")) & 1) != 0
    || (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("loopback")) )
  {
    *(_QWORD *)&__s1[8] = 0;
    *(_WORD *)__s1 = 528;
    *(_WORD *)&__s1[2] = bswap32(v6) >> 16;
    *(_DWORD *)&__s1[4] = 16777343;
    memset((char *)v29 + 4, 0, 24);
    LOWORD(v29[0]) = 7708;
    WORD1(v29[0]) = *(_WORD *)&__s1[2];
    v16 = &in6addr_loopback;
LABEL_18:
    *(in6_addr *)((char *)v29 + 8) = *v16;
    v17 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", __s1, 16));
    v18 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithBytes:length:](&OBJC_CLASS___NSMutableData, "dataWithBytes:length:", v29, 28));
    goto LABEL_19;
  }
  v21 = (const char *)objc_msgSend(objc_retainAutorelease(v12), "UTF8String");
  if ( getifaddrs(&v28) )
  {
    v18 = 0;
    v17 = 0;
  }
  else
  {
    v22 = v28;
    if ( v28 )
    {
      v17 = 0;
      v18 = 0;
      v23 = bswap32(v6) >> 16;
      do
      {
        if ( v17 || (v24 = v22->ifa_addr, v24->sa_family != 2) )
        {
          if ( !v18 )
          {
            ifa_addr = v22->ifa_addr;
            if ( ifa_addr->sa_family == 30
              && ((v26 = *ifa_addr,
                   *(sockaddr *)&__s1[12] = *(sockaddr *)&ifa_addr->sa_data[10],
                   *(sockaddr *)__s1 = v26,
                   !strcmp(v22->ifa_name, v21))
               || inet_ntop(30, &__s1[8], (char *)v29, 0x2Eu) && !strcmp((const char *)v29, v21)) )
            {
              *(_WORD *)&__s1[2] = v23;
              v18 = objc_retainAutoreleasedReturnValue(
                      +[NSMutableData dataWithBytes:length:](
                        &OBJC_CLASS___NSMutableData,
                        "dataWithBytes:length:",
                        __s1,
                        28));
            }
            else
            {
              v18 = 0;
            }
          }
        }
        else
        {
          v29[0] = *v24;
          if ( !strcmp(v22->ifa_name, v21) || inet_ntop(2, (char *)v29 + 4, __s1, 0x10u) && !strcmp(__s1, v21) )
          {
            WORD1(v29[0]) = v23;
            v17 = objc_retainAutoreleasedReturnValue(
                    +[NSMutableData dataWithBytes:length:](
                      &OBJC_CLASS___NSMutableData,
                      "dataWithBytes:length:",
                      v29,
                      16));
          }
          else
          {
            v17 = 0;
          }
        }
        v22 = v22->ifa_next;
      }
      while ( v22 );
      v27 = v28;
    }
    else
    {
      v27 = 0;
      v18 = 0;
      v17 = 0;
    }
    freeifaddrs(v27);
  }
LABEL_19:
  if ( a3 )
  {
    v19 = objc_retainAutorelease(v17);
    *a3 = v17;
  }
  if ( a4 )
  {
    v20 = objc_retainAutorelease(v18);
    *a4 = v18;
  }
  objc_release(v10);
  objc_release(v12);
  objc_release(v18);
  objc_release(v17);
  objc_release(v9);
}
