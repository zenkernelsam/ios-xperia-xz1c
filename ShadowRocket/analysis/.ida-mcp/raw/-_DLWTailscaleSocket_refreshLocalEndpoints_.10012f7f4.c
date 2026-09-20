// -[DLWTailscaleSocket refreshLocalEndpoints] @ 0x10012f7f4
void __cdecl -[DLWTailscaleSocket refreshLocalEndpoints](DLWTailscaleSocket *self, SEL a2)
{
  unsigned int v3; // w21
  unsigned int v4; // w22
  DLWInterfaceManager *v5; // x23
  id v6; // x20
  const char *v7; // x0
  const char *v8; // x23
  DLWLogger *v9; // x21
  int *v10; // x0
  DLWLogger *v11; // x21
  DLWLogger *v12; // x0
  ifaddrs *v13; // x28
  int v14; // w24
  ifaddrs *v15; // x25
  sockaddr *ifa_addr; // x27
  _OWORD *v17; // x8
  int sa_family; // w9
  char *v21; // x9
  sockaddr *ifa_netmask; // x11
  _OWORD *v23; // x10
  __int64 v24; // x8
  char *v25; // x11
  __int64 v26; // x21
  DLWLogger *v27; // x22
  ifaddrs *v28; // [xsp+10h] [xbp-2A80h] BYREF
  _BYTE v29[1560]; // [xsp+18h] [xbp-2A78h] BYREF
  _OWORD v30[576]; // [xsp+630h] [xbp-2460h] BYREF

  if ( self->_tc )
  {
    bzero(v30, 0x2400u);
    bzero(v29, 0x618u);
    v3 = -[DLWTailscaleSocket localUDP4Port](self, "localUDP4Port");
    v4 = -[DLWTailscaleSocket localUDP6Port](self, "localUDP6Port");
    v5 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager interfaceName](v5, "interfaceName"));
    objc_release(v5);
    if ( objc_msgSend(v6, "length") && (v7 = (const char *)objc_msgSend(objc_retainAutorelease(v6), "UTF8String")) != 0 )
    {
      v8 = v7;
      v28 = 0;
      if ( getifaddrs(&v28) )
      {
        if ( byte_100804E10 == 1 )
        {
          v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v10 = __error();
          -[DLWLogger log:format:](
            v9,
            "log:format:",
            1,
            CFSTR("tailscale: failed to enumerate local interfaces: %s"),
            strerror(*v10));
          objc_release(v9);
        }
        self->_localEndpointsReady = 0;
        goto LABEL_13;
      }
      v13 = v28;
      if ( v28 )
      {
        v14 = 0;
        v15 = v28;
        while ( 1 )
        {
          ifa_addr = v15->ifa_addr;
          if ( ifa_addr && !strcmp(v15->ifa_name, v8) && (v15->ifa_flags & 0x49) == 0x41 )
          {
            v17 = &v30[9 * v14];
            *((_BYTE *)v17 + 112) = 1;
            sa_family = ifa_addr->sa_family;
            if ( sa_family != 2 || v3 == 0 )
            {
              if ( sa_family != 30 || v4 == 0 )
                goto LABEL_36;
              *(_DWORD *)v17 = 2;
              v21 = &ifa_addr->sa_data[6];
              *(_OWORD *)((char *)v17 + 8) = *(_OWORD *)&ifa_addr->sa_data[6];
              *((_WORD *)v17 + 12) = v4;
              *((_DWORD *)v17 + 7) = *(_DWORD *)&ifa_addr[1].sa_data[6];
              *((_BYTE *)v17 + 120) = 1;
              ifa_netmask = v15->ifa_netmask;
              v23 = (_OWORD *)((char *)v17 + 121);
              if ( ifa_netmask && ifa_netmask->sa_family == 30 )
              {
                v24 = 0;
                v25 = &ifa_netmask->sa_data[6];
                do
                {
                  *((_BYTE *)v23 + v24) = v25[v24] & v21[v24];
                  ++v24;
                }
                while ( v24 != 16 );
              }
              else
              {
                *v23 = *(_OWORD *)v21;
                *(_QWORD *)((char *)v17 + 129) = 0;
              }
            }
            else
            {
              *(_DWORD *)v17 = 1;
              *((_DWORD *)v17 + 2) = *(_DWORD *)&ifa_addr->sa_data[2];
              *((_WORD *)v17 + 6) = v3;
            }
            ++v14;
          }
LABEL_36:
          v15 = v15->ifa_next;
          if ( !v15 || v14 >= 64 )
            goto LABEL_40;
        }
      }
      v14 = 0;
LABEL_40:
      freeifaddrs(v13);
      v26 = tailscale_build_local_endpoints((int)v30, v14, v29);
      self->_localEndpointsReady = (int)v26 > 0;
      if ( (tailscale_client_set_local_endpoints(self->_tc, v29, v26) & 1) == 0 )
        goto LABEL_13;
      if ( byte_100804E10 != 1 )
        goto LABEL_12;
      v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v27, "log:format:", 2, CFSTR("tailscale: local endpoints changed count=%d"), v26);
      v12 = v27;
    }
    else
    {
      self->_localEndpointsReady = 0;
      if ( !(unsigned int)tailscale_client_set_local_endpoints(self->_tc, v29, 0) )
      {
LABEL_13:
        -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
        objc_release(v6);
        return;
      }
      if ( byte_100804E10 != 1 )
      {
LABEL_12:
        tailscale_client_request_stun_probe(self->_tc);
        -[DLWTailscaleSocket handleAdvertisedEndpointUpdateIfNeeded](self, "handleAdvertisedEndpointUpdateIfNeeded");
        -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
        goto LABEL_13;
      }
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v11, "log:format:", 2, CFSTR("tailscale: local endpoints changed count=0"));
      v12 = v11;
    }
    objc_release(v12);
    goto LABEL_12;
  }
}
