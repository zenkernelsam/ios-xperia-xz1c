// -[DLWTailscaleSocket tailscaleStatusSnapshotOnQueueRefreshingRTT:] @ 0x100137f18
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWTailscaleSocket tailscaleStatusSnapshotOnQueueRefreshingRTT:](
        DLWTailscaleSocket *self,
        SEL a2,
        bool a3)
{
  _BOOL8 v3; // x23
  tailscale_client *tc; // x0
  unsigned int state; // w28
  _BOOL8 v7; // x20
  _BOOL8 v8; // x21
  tailscale_client *v9; // x0
  __int64 v10; // x1
  __int64 netmap; // x22
  tailscale_client *v12; // x0
  _BYTE *selected_exit_node_id; // x26
  NSString *p_isa; // x27
  __int64 v15; // x2
  char v16; // w24
  NSMutableArray *v17; // x21
  bool v18; // zf
  NSString *v19; // x26
  __CFString *v20; // x0
  __CFString *v21; // x26
  __CFString *v22; // x0
  NSString *v23; // x8
  id v24; // x26
  __int64 v25; // x20
  __int64 v26; // x27
  id v27; // x28
  const __CFString *v28; // x8
  const __CFString *authURL; // x9
  NSMutableArray *v30; // x9
  __int64 v31; // x2
  __int64 v32; // x2
  NSNumber *v33; // x22
  NSNumber *v34; // x24
  unsigned __int8 v35; // w8
  NSNumber *v36; // x0
  NSNumber *v37; // x25
  const __CFString *v38; // x9
  NSNumber *v39; // x26
  NSString *v40; // x23
  NSNumber *v41; // x27
  NSNumber *v42; // x28
  NSDictionary *v43; // x19
  unsigned int v45; // [xsp+8h] [xbp-128h]
  bool v46; // [xsp+Ch] [xbp-124h]
  NSString *v47; // [xsp+10h] [xbp-120h]
  bool v48; // [xsp+18h] [xbp-118h]
  NSNumber *v49; // [xsp+18h] [xbp-118h]
  _QWORD v50[11]; // [xsp+20h] [xbp-110h] BYREF
  _QWORD v51[11]; // [xsp+78h] [xbp-B8h] BYREF

  v3 = a3;
  tc = self->_tc;
  if ( !tc )
  {
    v7 = 0;
    state = 0;
    v48 = 0;
LABEL_10:
    p_isa = objc_retain(self->_resolvedExitNodeID);
    selected_exit_node_id = 0;
    netmap = 0;
    v15 = 0;
LABEL_11:
    v16 = 1;
    goto LABEL_15;
  }
  state = tailscale_client_get_state(tc);
  v48 = state == 4;
  v8 = state == 4 && -[DLWTailscaleSocket isControlPlaneActiveOnQueue](self, "isControlPlaneActiveOnQueue");
  v9 = self->_tc;
  if ( !v9 )
  {
    v7 = v8;
    goto LABEL_10;
  }
  netmap = tailscale_client_get_netmap(v9);
  v12 = self->_tc;
  if ( v12 )
    selected_exit_node_id = (_BYTE *)tailscale_client_get_selected_exit_node_id(v12, v10);
  else
    selected_exit_node_id = 0;
  p_isa = objc_retain(self->_resolvedExitNodeID);
  v7 = v8;
  if ( !netmap )
  {
    v15 = 0;
    goto LABEL_11;
  }
  v16 = 0;
  v15 = *(int *)(netmap + 62904) + 1LL;
LABEL_15:
  v17 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", v15));
  if ( -[NSString length](p_isa, "length") )
    v18 = 1;
  else
    v18 = selected_exit_node_id == 0;
  if ( !v18 && *selected_exit_node_id )
  {
    v19 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", selected_exit_node_id));
    objc_release(p_isa);
    p_isa = v19;
  }
  if ( -[NSString length](p_isa, "length") )
  {
    if ( (v16 & 1) != 0 )
      goto LABEL_35;
    goto LABEL_27;
  }
  v20 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  v21 = v20;
  if ( !v20 )
    v20 = &stru_100735290;
  v22 = objc_retain(v20);
  v23 = p_isa;
  p_isa = &v22->isa;
  objc_release(v23);
  objc_release(v21);
  if ( (v16 & 1) == 0 )
  {
LABEL_27:
    v45 = state;
    v46 = v7;
    v47 = p_isa;
    v24 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tailscaleSelfSnapshot:running:](self, "tailscaleSelfSnapshot:running:", netmap, v7));
    if ( objc_msgSend(v24, "count") )
      -[NSMutableArray addObject:](v17, "addObject:", v24);
    if ( *(int *)(netmap + 62904) >= 1 )
    {
      v25 = 0;
      v26 = netmap + 440;
      do
      {
        v27 = objc_retainAutoreleasedReturnValue(
                -[DLWTailscaleSocket tailscalePeerSnapshot:refreshRTT:](
                  self,
                  "tailscalePeerSnapshot:refreshRTT:",
                  v26,
                  v3));
        if ( objc_msgSend(v27, "count") )
          -[NSMutableArray addObject:](v17, "addObject:", v27);
        objc_release(v27);
        ++v25;
        v26 += 976;
      }
      while ( v25 < *(int *)(netmap + 62904) );
    }
    objc_release(v24);
    p_isa = v47;
    state = v45;
    LOBYTE(v7) = v46;
  }
LABEL_35:
  if ( state > 6 )
    v28 = CFSTR("unknown");
  else
    v28 = off_10071C008[state];
  if ( !v7 && v48 )
    v28 = CFSTR("disconnected");
  if ( self->_onDemandIdle )
    v28 = CFSTR("onDemand");
  v50[0] = CFSTR("state");
  v50[1] = CFSTR("authURL");
  authURL = (const __CFString *)self->_authURL;
  if ( !authURL )
    authURL = &stru_100735290;
  v51[0] = v28;
  v51[1] = authURL;
  v30 = (NSMutableArray *)__NSArray0__;
  if ( v17 )
    v30 = v17;
  v51[2] = v30;
  v50[2] = CFSTR("devices");
  v50[3] = CFSTR("peerCount");
  if ( (v16 & 1) != 0 )
    v31 = 0;
  else
    v31 = *(unsigned int *)(netmap + 62904);
  v49 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v31));
  v51[3] = v49;
  v50[4] = CFSTR("mapRev");
  if ( (v16 & 1) != 0 )
    v32 = 0;
  else
    v32 = *(_QWORD *)(netmap + 126672);
  v33 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", v32));
  v51[4] = v33;
  v50[5] = CFSTR("networkConfigured");
  v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", self->_networkConfigured));
  v51[5] = v34;
  v50[6] = CFSTR("lwipReady");
  v35 = atomic_load((unsigned __int8 *)&self->_lwipRoutingReady);
  v36 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v35 & 1));
  v37 = v36;
  if ( p_isa )
    v38 = (const __CFString *)p_isa;
  else
    v38 = &stru_100735290;
  v51[6] = v36;
  v51[7] = v38;
  v50[7] = CFSTR("exitNode");
  v50[8] = CFSTR("exitNodeReady");
  v39 = objc_retainAutoreleasedReturnValue(
          +[NSNumber numberWithBool:](
            &OBJC_CLASS___NSNumber,
            "numberWithBool:",
            -[DLWTailscaleSocket hasExitNodeRouting](self, "hasExitNodeRouting")));
  v51[8] = v39;
  v50[9] = CFSTR("lowPowerMode");
  v40 = p_isa;
  v41 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", self->_lowPowerMode));
  v51[9] = v41;
  v50[10] = CFSTR("onDemandIdle");
  v42 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", self->_onDemandIdle));
  v51[10] = v42;
  v43 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v51,
            v50,
            11));
  objc_release(v42);
  objc_release(v41);
  objc_release(v39);
  objc_release(v37);
  objc_release(v34);
  objc_release(v33);
  objc_release(v49);
  objc_release(v17);
  objc_release(v40);
  return objc_autoreleaseReturnValue(v43);
}
