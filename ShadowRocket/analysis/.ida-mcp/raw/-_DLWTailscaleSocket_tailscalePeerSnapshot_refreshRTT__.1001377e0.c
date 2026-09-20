// -[DLWTailscaleSocket tailscalePeerSnapshot:refreshRTT:] @ 0x1001377e0
id __cdecl -[DLWTailscaleSocket tailscalePeerSnapshot:refreshRTT:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $69DBF73A454DE97B11931B7142F05D42 *a3,
        bool a4)
{
  _BOOL4 v4; // w20
  __CFString *v7; // x0
  __CFString *v8; // x21
  __CFString *v9; // x19
  __CFString *v10; // x0
  __CFString *v11; // x21
  __CFString *v12; // x23
  id v13; // x27
  int peer_path_rtt; // w24
  id v15; // x9
  NSNumber *v16; // x23
  _BOOL8 v17; // x2
  NSNumber *v18; // x25
  NSNumber *v19; // x26
  NSNumber *v20; // x27
  NSNumber *v21; // x28
  NSNumber *v22; // x20
  NSNumber *v23; // x22
  const __CFString *v24; // x8
  __int64 v25; // x2
  NSNumber *v26; // x21
  NSDictionary *v27; // x24
  id v29; // [xsp+8h] [xbp-138h]
  __CFString *v30; // [xsp+10h] [xbp-130h]
  __int64 v31; // [xsp+18h] [xbp-128h] BYREF
  _QWORD v32[12]; // [xsp+20h] [xbp-120h] BYREF
  _QWORD v33[12]; // [xsp+80h] [xbp-C0h] BYREF

  if ( !a3 )
    return objc_autoreleaseReturnValue(objc_retain(__NSDictionary0__));
  v4 = a4;
  v7 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_100137BEC(a3->var1));
  v8 = v7;
  if ( !v7 )
    v7 = &stru_100735290;
  v9 = objc_retain(v7);
  objc_release(v8);
  v10 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_100137BEC(a3->var5));
  v11 = v10;
  if ( !v10 )
    v10 = v9;
  v12 = objc_retain(v10);
  objc_release(v11);
  v13 = objc_retainAutoreleasedReturnValue(
          -[DLWTailscaleSocket tailscaleAddressesForPrefixes:count:includePrefix:](
            self,
            "tailscaleAddressesForPrefixes:count:includePrefix:",
            a3->var6,
            (unsigned int)a3->var7,
            0));
  v31 = 0;
  if ( v4 && !self->_onDemandIdle && a3->var18 && self->_tc && -[__CFString length](v9, "length") )
    tailscale_client_refresh_peer_rtt(self->_tc, a3->var1);
  if ( self->_tc && -[__CFString length](v9, "length") )
    peer_path_rtt = tailscale_client_get_peer_path_rtt(self->_tc, a3->var1, (char *)&v31 + 4, &v31);
  else
    peer_path_rtt = 0;
  v32[0] = CFSTR("stableID");
  v32[1] = CFSTR("name");
  v33[0] = v9;
  v33[1] = v12;
  v30 = v12;
  v15 = (id)__NSArray0__;
  if ( v13 )
    v15 = v13;
  v33[2] = v15;
  v32[2] = CFSTR("addresses");
  v32[3] = CFSTR("online");
  v16 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", a3->var18));
  v33[3] = v16;
  v32[4] = CFSTR("active");
  v29 = v13;
  v17 = self->_tc && -[__CFString length](v9, "length") && tailscale_client_has_peer_tunnel((int)self->_tc, a3->var1);
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v17));
  v33[4] = v18;
  v32[5] = CFSTR("isExitNode");
  v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", a3->var19));
  v33[5] = v19;
  v32[6] = CFSTR("exitNodeForThisNode");
  v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", a3->var20));
  v33[6] = v20;
  v32[7] = CFSTR("isSelf");
  v21 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  v33[7] = v21;
  v32[8] = CFSTR("homeDERP");
  v22 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", a3->var12));
  v33[8] = v22;
  v32[9] = CFSTR("lastSeen");
  v23 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedLongLong:](&OBJC_CLASS___NSNumber, "numberWithUnsignedLongLong:", a3->var17));
  v33[9] = v23;
  v32[10] = CFSTR("path");
  if ( peer_path_rtt && (unsigned int)(HIDWORD(v31) - 1) <= 3 )
    v24 = off_10071BFE8[HIDWORD(v31) - 1];
  else
    v24 = CFSTR("none");
  v33[10] = v24;
  v32[11] = CFSTR("rttUS");
  if ( peer_path_rtt )
    v25 = (unsigned int)v31;
  else
    v25 = 0;
  v26 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v25));
  v33[11] = v26;
  v27 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v33,
            v32,
            12));
  objc_release(v26);
  objc_release(v23);
  objc_release(v22);
  objc_release(v21);
  objc_release(v20);
  objc_release(v19);
  objc_release(v18);
  objc_release(v16);
  objc_release(v29);
  objc_release(v30);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v27);
}
