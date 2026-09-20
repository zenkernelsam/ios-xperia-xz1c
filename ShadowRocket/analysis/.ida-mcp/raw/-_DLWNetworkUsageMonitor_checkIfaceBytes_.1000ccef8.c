// -[DLWNetworkUsageMonitor checkIfaceBytes] @ 0x1000ccef8
void __cdecl -[DLWNetworkUsageMonitor checkIfaceBytes](DLWNetworkUsageMonitor *self, SEL a2)
{
  signed __int64 v2; // x24
  unsigned int v3; // w26
  unsigned int v4; // w28
  __int64 v5; // x21
  __int64 v6; // x20
  __int64 v7; // x22
  const char *v8; // x27
  int v9; // w23
  int v10; // w19
  int v11; // w22
  int v12; // w8
  bool v13; // zf
  int v14; // w8
  int v15; // w8
  int v16; // w0
  signed __int64 v17; // x27
  signed __int64 inBytes; // x8
  signed __int64 outBytes; // x9
  bool v20; // cc
  signed __int64 v21; // x8
  signed __int64 v22; // x25
  signed __int64 v24; // x26
  NSNumber *v25; // x23
  NSNumber *v26; // x22
  NSNumber *v27; // x21
  NSNumber *v28; // x24
  NSNumber *v29; // x25
  NSNumber *v30; // x26
  NSNumber *v31; // x27
  NSNumber *v32; // x28
  NSDictionary *v33; // x20
  id v34; // x21
  ifaddrs *v35; // [xsp+8h] [xbp-148h]
  unsigned int v36; // [xsp+14h] [xbp-13Ch]
  unsigned int v38; // [xsp+24h] [xbp-12Ch]
  _QWORD block[4]; // [xsp+28h] [xbp-128h] BYREF
  id v40; // [xsp+48h] [xbp-108h]
  id v41; // [xsp+50h] [xbp-100h]
  id v42; // [xsp+58h] [xbp-F8h] BYREF
  id location; // [xsp+60h] [xbp-F0h] BYREF
  ifaddrs *v44; // [xsp+68h] [xbp-E8h] BYREF
  _QWORD v45[8]; // [xsp+70h] [xbp-E0h] BYREF
  _QWORD v46[8]; // [xsp+B0h] [xbp-A0h] BYREF

  v44 = 0;
  if ( getifaddrs(&v44) != -1 )
  {
    v2 = (signed __int64)v44;
    v35 = v44;
    if ( v44 )
    {
      v3 = 0;
      v4 = 0;
      v38 = 0;
      v36 = 0;
      v5 = 0;
      v6 = 0;
      do
      {
        if ( *(_BYTE *)(*(_QWORD *)(v2 + 24) + 1LL) == 18 && (*(_BYTE *)(v2 + 16) & 0x41) != 0 )
        {
          v7 = *(_QWORD *)(v2 + 48);
          if ( v7 )
          {
            v8 = *(const char **)(v2 + 8);
            v9 = *(unsigned __int8 *)v8;
            if ( v9 != 108 || v8[1] != 111 )
            {
              if ( strncmp(*(const char **)(v2 + 8), "utun", 4u) )
              {
                v10 = *(_DWORD *)(v7 + 40);
                v11 = *(_DWORD *)(v7 + 44);
                if ( v9 == 101 )
                {
                  v12 = *((unsigned __int8 *)v8 + 1);
                  v13 = v12 == 110;
                  if ( v12 == 110 )
                    v14 = v11;
                  else
                    v14 = 0;
                  v36 += v14;
                  if ( v13 )
                    v15 = v10;
                  else
                    v15 = 0;
                }
                else
                {
                  v15 = 0;
                }
                v3 += v10;
                v4 += v11;
                v38 += v15;
                v16 = strncmp(v8, "pdp_ip", 6u);
                if ( v16 )
                  v6 = (unsigned int)v6;
                else
                  v6 = (unsigned int)(v11 + v6);
                if ( v16 )
                  v5 = (unsigned int)v5;
                else
                  v5 = (unsigned int)(v10 + v5);
              }
            }
          }
        }
        v2 = *(_QWORD *)v2;
      }
      while ( v2 );
      v17 = v3;
      v2 = v4;
    }
    else
    {
      v6 = 0;
      v5 = 0;
      v36 = 0;
      v38 = 0;
      v17 = 0;
    }
    freeifaddrs(v35);
    inBytes = self->_inBytes;
    outBytes = self->_outBytes;
    v20 = inBytes <= 0 || v17 <= inBytes;
    v21 = v17 - inBytes;
    if ( v20 )
      v22 = 0;
    else
      v22 = v21;
    if ( outBytes <= 0 || v2 <= outBytes )
      v24 = 0;
    else
      v24 = v2 - outBytes;
    self->_inBytes = v17;
    self->_outBytes = v2;
    v45[0] = CFSTR("wifiInBytes");
    v25 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v38));
    v46[0] = v25;
    v45[1] = CFSTR("wifiOutBytes");
    v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v36));
    v46[1] = v26;
    v45[2] = CFSTR("cellularInBytes");
    v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v5));
    v46[2] = v27;
    v45[3] = CFSTR("cellularOutBytes");
    v28 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v6));
    v46[3] = v28;
    v45[4] = CFSTR("inPerBytes");
    v29 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v22));
    v46[4] = v29;
    v45[5] = CFSTR("outPerBytes");
    v30 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithLongLong:](&OBJC_CLASS___NSNumber, "numberWithLongLong:", v24));
    v46[5] = v30;
    v45[6] = CFSTR("successes");
    v31 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
    v46[6] = v31;
    v45[7] = CFSTR("failures");
    v32 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
    v46[7] = v32;
    v33 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v46,
              v45,
              8));
    objc_release(v32);
    objc_release(v31);
    objc_release(v30);
    objc_release(v29);
    objc_release(v28);
    objc_release(v27);
    objc_release(v26);
    objc_release(v25);
    v34 = objc_retainBlock(self->_block);
    if ( v34 )
    {
      objc_initWeak(&location, self);
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000CD33C;
      block[3] = &unk_10071AED0;
      objc_copyWeak(&v42, &location);
      v41 = objc_retain(v34);
      v40 = objc_retain(v33);
      dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
      objc_release(v40);
      objc_release(v41);
      objc_destroyWeak(&v42);
      objc_destroyWeak(&location);
    }
    else
    {
      -[DLWNetworkUsageMonitor suspend](self, "suspend");
    }
    objc_release(v34);
    objc_release(v33);
  }
}
