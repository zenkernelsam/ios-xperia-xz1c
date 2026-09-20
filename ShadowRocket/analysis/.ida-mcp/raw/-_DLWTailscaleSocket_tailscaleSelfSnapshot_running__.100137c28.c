// -[DLWTailscaleSocket tailscaleSelfSnapshot:running:] @ 0x100137c28
// local variable allocation has failed, the output may be wrong!
id __cdecl -[DLWTailscaleSocket tailscaleSelfSnapshot:running:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $2C9ADDBBC151F13CF6D66E6040F8D814 *a3,
        bool a4)
{
  _BOOL8 v4; // x22
  __CFString *v7; // x0
  __CFString *v8; // x21
  id v9; // x0
  void *v10; // x19
  id v11; // x9
  NSNumber *v12; // x21
  NSNumber *v13; // x22
  NSNumber *v14; // x24
  NSNumber *v15; // x25
  NSNumber *v16; // x26
  NSNumber *v17; // x27
  NSNumber *v18; // x28
  NSNumber *v19; // x20
  NSDictionary *v20; // x23
  __CFString *v22; // [xsp+8h] [xbp-128h]
  _QWORD v23[12]; // [xsp+10h] [xbp-120h] BYREF
  _QWORD v24[12]; // [xsp+70h] [xbp-C0h] BYREF

  if ( !a3 )
    return objc_autoreleaseReturnValue(objc_retain(__NSDictionary0__));
  v4 = a4;
  v7 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_100137BEC(a3->var6));
  v8 = v7;
  if ( !v7 )
    v7 = &stru_100735290;
  v22 = objc_retain(v7);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(
         -[DLWTailscaleSocket tailscaleAddressesForPrefixes:count:includePrefix:](
           self,
           "tailscaleAddressesForPrefixes:count:includePrefix:",
           a3->var8,
           (unsigned int)a3->var9,
           0));
  v10 = v9;
  v23[0] = CFSTR("stableID");
  v23[1] = CFSTR("name");
  v24[0] = &stru_100735290;
  v24[1] = v22;
  v11 = (id)__NSArray0__;
  if ( v9 )
    v11 = v9;
  v24[2] = v11;
  v23[2] = CFSTR("addresses");
  v23[3] = CFSTR("online");
  v12 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v4));
  v24[3] = v12;
  v23[4] = CFSTR("active");
  v13 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v4));
  v24[4] = v13;
  v23[5] = CFSTR("isExitNode");
  v14 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  v24[5] = v14;
  v23[6] = CFSTR("exitNodeForThisNode");
  v15 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
  v24[6] = v15;
  v23[7] = CFSTR("isSelf");
  v16 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v24[7] = v16;
  v23[8] = CFSTR("homeDERP");
  v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedShort:](&OBJC_CLASS___NSNumber, "numberWithUnsignedShort:", a3->var10));
  v24[8] = v17;
  v23[9] = CFSTR("lastSeen");
  v18 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  v24[9] = v18;
  v24[10] = CFSTR("self");
  v23[10] = CFSTR("path");
  v23[11] = CFSTR("rttUS");
  v19 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 0));
  v24[11] = v19;
  v20 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v24,
            v23,
            12));
  objc_release(v22);
  objc_release(v19);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v20);
}
