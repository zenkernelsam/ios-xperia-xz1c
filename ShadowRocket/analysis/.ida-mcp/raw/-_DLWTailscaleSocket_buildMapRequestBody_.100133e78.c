// -[DLWTailscaleSocket buildMapRequestBody] @ 0x100133e78
id __cdecl -[DLWTailscaleSocket buildMapRequestBody](DLWTailscaleSocket *self, SEL a2)
{
  signed __int64 mapPhase; // x22
  bool v4; // w8
  _BOOL8 v5; // x23
  _BOOL8 v6; // x24
  const char *v7; // x20
  NSString *v8; // x20
  NSUInteger v9; // x21
  NSString *v10; // x21
  tailscale_client *tc; // x0
  int advertised_endpoints; // w8
  unsigned __int8 *var13; // x9
  _BYTE *v14; // x10
  _BYTE *v15; // x9
  char v16; // w8
  tailscale_client *v17; // x0
  char v18; // w8
  tailscale_client *v19; // x0
  char has_ipv6; // w0
  NSData *v21; // x0
  const char *v22; // x21
  _BOOL8 v23; // x26
  DLWLogger *v24; // x22
  const char *v25; // x0
  const char *v26; // x8
  const char *v27; // x10
  int v29; // [xsp+40h] [xbp-870h] BYREF
  __int64 v30; // [xsp+48h] [xbp-868h]
  bool v31; // [xsp+50h] [xbp-860h]
  bool v32; // [xsp+51h] [xbp-85Fh]
  bool v33; // [xsp+52h] [xbp-85Eh]
  bool v34; // [xsp+53h] [xbp-85Dh]
  char v35; // [xsp+54h] [xbp-85Ch]
  __int64 v36; // [xsp+58h] [xbp-858h]
  __int64 v37; // [xsp+60h] [xbp-850h]
  __int64 v38; // [xsp+68h] [xbp-848h]
  const char *v39; // [xsp+70h] [xbp-840h]
  unsigned __int8 *v40; // [xsp+78h] [xbp-838h]
  __int64 v41; // [xsp+80h] [xbp-830h]
  __int64 v42; // [xsp+88h] [xbp-828h]
  _BYTE *v43; // [xsp+90h] [xbp-820h]
  int v44; // [xsp+98h] [xbp-818h]
  _BYTE *v45; // [xsp+A0h] [xbp-810h]
  int v46; // [xsp+A8h] [xbp-808h]
  __int64 v47; // [xsp+B0h] [xbp-800h]
  const char *v48; // [xsp+B8h] [xbp-7F8h]
  char v49; // [xsp+C0h] [xbp-7F0h]
  bool v50; // [xsp+C1h] [xbp-7EFh]
  char v51; // [xsp+C2h] [xbp-7EEh]
  char v52; // [xsp+C3h] [xbp-7EDh]
  char v53; // [xsp+C4h] [xbp-7ECh]
  unsigned __int16 preferredDERP; // [xsp+C6h] [xbp-7EAh]
  _BYTE v55[16]; // [xsp+C8h] [xbp-7E8h] BYREF
  _BYTE v56[1920]; // [xsp+D8h] [xbp-7D8h] BYREF

  mapPhase = self->_mapPhase;
  v4 = mapPhase == 2 && !self->_mapUpdateRequestInFlight;
  v5 = v4;
  v6 = !v4;
  if ( -[NSString length](self->_resolvedExitNodeID, "length") )
  {
    v7 = -[NSString UTF8String](self->_resolvedExitNodeID, "UTF8String");
  }
  else if ( self->_mapPhase
         && (v8 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode")),
             v9 = -[NSString length](v8, "length"),
             objc_release(v8),
             v9) )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
    v7 = -[NSString UTF8String](objc_retainAutorelease(v10), "UTF8String");
    objc_release(v10);
  }
  else
  {
    v7 = 0;
  }
  tc = self->_tc;
  if ( tc )
  {
    advertised_endpoints = tailscale_client_get_advertised_endpoints(tc, v56, v55, 16);
    tc = self->_tc;
  }
  else
  {
    advertised_endpoints = 0;
  }
  v29 = 121;
  v30 = 0;
  v31 = v5;
  v32 = v5;
  v33 = v6;
  v34 = mapPhase == 0;
  v35 = 0;
  v36 = 0;
  v37 = 0;
  v38 = 0;
  v39 = "1.86.0";
  var13 = tc->var13;
  if ( !tc )
    var13 = 0;
  v14 = v56;
  if ( advertised_endpoints <= 0 )
    v14 = 0;
  v40 = var13;
  v41 = 0;
  v42 = 0;
  v43 = v14;
  v44 = advertised_endpoints;
  v15 = v55;
  if ( advertised_endpoints <= 0 )
    v15 = 0;
  v45 = v15;
  v46 = advertised_endpoints;
  v47 = 0;
  v48 = v7;
  v49 = 1;
  v50 = self->_mapPhase != 0;
  if ( !tc )
  {
    v51 = 1;
    goto LABEL_24;
  }
  v16 = tailscale_client_netcheck_working_udp();
  v17 = self->_tc;
  v51 = v16;
  if ( !v17 )
  {
LABEL_24:
    v52 = 0;
    goto LABEL_25;
  }
  v18 = tailscale_client_netcheck_working_ipv6();
  v19 = self->_tc;
  v52 = v18;
  if ( v19 )
  {
    has_ipv6 = tailscale_client_netcheck_os_has_ipv6();
    goto LABEL_26;
  }
LABEL_25:
  has_ipv6 = 1;
LABEL_26:
  v53 = has_ipv6;
  preferredDERP = self->_preferredDERP;
  v21 = (NSData *)control_build_map_request_json(&v29, &self->_keys);
  if ( v21 )
  {
    v22 = (const char *)v21;
    if ( byte_100804E10 == 1 )
    {
      v23 = mapPhase == 0;
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = -[DLWTailscaleSocket mapPhaseName](self, "mapPhaseName");
      if ( self->_mapUpdateRequestInFlight )
        v26 = ",update";
      else
        v26 = "";
      v27 = "<none>";
      if ( v7 )
        v27 = v7;
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        2,
        CFSTR("tailscale: sending MapRequest(%s%s) stream=%d read_only=%d omit_peers=%d preferred_derp=%u exit=%s"),
        v25,
        v26,
        v5,
        v23,
        v6,
        self->_preferredDERP,
        v27);
      objc_release(v24);
    }
    v21 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v22,
              strlen(v22),
              1));
  }
  return objc_autoreleaseReturnValue(v21);
}
