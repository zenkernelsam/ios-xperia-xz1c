// -[DLWXHTTPConfig parseOptions:] @ 0x100146130
void __cdecl -[DLWXHTTPConfig parseOptions:](DLWXHTTPConfig *self, SEL a2, id a3)
{
  id v4; // x19
  __int64 v5; // x0
  id v6; // x20
  _QWORD *v7; // x21
  id v8; // x20
  _QWORD *v9; // x25
  _QWORD *v10; // x26
  _QWORD *v11; // x20
  _QWORD *v12; // x28
  _QWORD *v13; // x27
  DLWXHTTPRangeConfig *v14; // x21
  id v15; // x24
  DLWXHTTPRangeConfig *v16; // x21
  DLWXHTTPRangeConfig *v17; // x24
  unsigned int v18; // w23
  id v19; // x21
  NSString *v20; // x21
  id v21; // x23
  NSString *v22; // x21
  id v23; // x23
  NSString *v24; // x21
  id v25; // x23
  NSString *v26; // x21
  id v27; // x23
  NSString *v28; // x23
  NSString *v29; // x20
  NSString *v30; // x23
  NSString *v31; // x23
  NSString *v32; // x23
  id v33; // x24
  NSString *v34; // x23
  id v35; // x24
  NSString *v36; // x23
  id v37; // x24
  DLWXHTTPRangeConfig *v38; // x23
  id v39; // x24
  NSString *v40; // x23
  id v41; // x24
  NSString *v42; // x23
  id v43; // x24
  NSString *v44; // x23
  id v45; // x24
  NSString *v46; // x23
  id v47; // x24
  DLWXHTTPRangeConfig *v48; // x23
  id v49; // x24
  DLWXHTTPRangeConfig *v50; // x23
  id v51; // x24
  DLWXHTTPRangeConfig *v52; // x23
  id v53; // x24
  DLWXHTTPXmuxConfig *v54; // x23
  DLWXHTTPRangeConfig *v55; // x24
  id v56; // x21
  DLWXHTTPXmuxConfig *v57; // x20
  DLWXHTTPXmuxConfig *v58; // x20
  DLWXHTTPRangeConfig *v59; // x21
  id v60; // x23
  DLWXHTTPXmuxConfig *v61; // x24
  DLWXHTTPXmuxConfig *v62; // x20
  DLWXHTTPRangeConfig *v63; // x21
  id v64; // x23
  DLWXHTTPXmuxConfig *v65; // x24
  DLWXHTTPXmuxConfig *v66; // x20
  DLWXHTTPRangeConfig *v67; // x21
  id v68; // x23
  DLWXHTTPXmuxConfig *v69; // x24
  DLWXHTTPXmuxConfig *v70; // x20
  DLWXHTTPRangeConfig *v71; // x21
  id v72; // x23
  DLWXHTTPXmuxConfig *v73; // x24
  DLWXHTTPXmuxConfig *v74; // x20
  __int64 v75; // x21
  DLWXHTTPXmuxConfig *v76; // x23
  id v77; // x20
  __int64 v78; // x0
  unsigned __int16 v79; // w8
  id v80; // x20
  id v81; // x20
  NSString *v82; // x24
  NSString *v83; // x20
  unsigned int v84; // w21
  NSString *v85; // x24
  NSString *v86; // x20
  NSUInteger v87; // x21
  const __CFString *v88; // x2
  NSString *v89; // x24
  NSString *v90; // x20
  NSUInteger v91; // x21
  const __CFString *v92; // x2
  NSString *v93; // x24
  NSString *v94; // x20
  NSString *v95; // x20
  NSUInteger v96; // x21
  const __CFString *v97; // x2
  NSString *v98; // [xsp+20h] [xbp-170h]
  NSSet *v99; // [xsp+28h] [xbp-168h]
  NSSet *v100; // [xsp+30h] [xbp-160h]
  NSSet *v101; // [xsp+38h] [xbp-158h]
  NSSet *v102; // [xsp+40h] [xbp-150h]
  _QWORD *v103; // [xsp+48h] [xbp-148h]
  _QWORD v104[4]; // [xsp+50h] [xbp-140h] BYREF
  id v105; // [xsp+70h] [xbp-120h]
  _QWORD v106[4]; // [xsp+78h] [xbp-118h] BYREF
  id v107; // [xsp+98h] [xbp-F8h]
  _QWORD v108[4]; // [xsp+A0h] [xbp-F0h] BYREF
  id v109; // [xsp+C0h] [xbp-D0h]
  _QWORD v110[5]; // [xsp+C8h] [xbp-C8h] BYREF
  id v111; // [xsp+F0h] [xbp-A0h]
  _QWORD v112[5]; // [xsp+F8h] [xbp-98h] BYREF
  id v113; // [xsp+120h] [xbp-70h]

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 && objc_msgSend(v4, "count") )
  {
    v102 = objc_retainAutoreleasedReturnValue(
             +[NSSet setWithObjects:](
               &OBJC_CLASS___NSSet,
               "setWithObjects:",
               CFSTR("cookie"),
               CFSTR("header"),
               CFSTR("query"),
               CFSTR("queryInHeader"),
               0));
    v101 = objc_retainAutoreleasedReturnValue(+[NSSet setWithObjects:](&OBJC_CLASS___NSSet, "setWithObjects:", CFSTR("repeat-x"), CFSTR("tokenish"), 0));
    v100 = objc_retainAutoreleasedReturnValue(
             +[NSSet setWithObjects:](
               &OBJC_CLASS___NSSet,
               "setWithObjects:",
               CFSTR("path"),
               CFSTR("cookie"),
               CFSTR("header"),
               CFSTR("query"),
               0));
    v99 = objc_retainAutoreleasedReturnValue(
            +[NSSet setWithObjects:](
              &OBJC_CLASS___NSSet,
              "setWithObjects:",
              CFSTR("auto"),
              CFSTR("body"),
              CFSTR("cookie"),
              CFSTR("header"),
              0));
    v112[0] = _NSConcreteStackBlock;
    v112[1] = 3254779904LL;
    v112[2] = sub_10014712C;
    v112[3] = &unk_10071C0E0;
    v112[4] = self;
    v6 = objc_retain(v4);
    v113 = v6;
    v7 = objc_retainBlock(v112);
    v110[0] = _NSConcreteStackBlock;
    v110[1] = 3254779904LL;
    v110[2] = sub_1001471A8;
    v110[3] = &unk_10071C110;
    v110[4] = self;
    v8 = objc_retain(v6);
    v111 = v8;
    v9 = objc_retainBlock(v110);
    v108[0] = _NSConcreteStackBlock;
    v108[1] = 3254779904LL;
    v108[2] = sub_100147204;
    v108[3] = &unk_10071C140;
    v109 = objc_retain(v8);
    v10 = objc_retainBlock(v108);
    v106[0] = _NSConcreteStackBlock;
    v106[1] = 3254779904LL;
    v106[2] = sub_1001472AC;
    v106[3] = &unk_10071C170;
    v11 = objc_retain(v7);
    v107 = v11;
    v12 = objc_retainBlock(v106);
    v104[0] = _NSConcreteStackBlock;
    v104[1] = 3254779904LL;
    v104[2] = sub_100147354;
    v104[3] = &unk_10071C1A0;
    v13 = objc_retain(v11);
    v105 = v13;
    v103 = objc_retainBlock(v104);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](self, "xPaddingBytes"));
    v15 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("xPaddingBytes"),
                                                   v14));
    -[DLWXHTTPConfig setXPaddingBytes:](self, "setXPaddingBytes:", v15);
    objc_release(v15);
    objc_release(v14);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](self, "xPaddingBytes"));
    if ( -[DLWXHTTPRangeConfig from](v16, "from") )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingBytes](self, "xPaddingBytes"));
      v18 = -[DLWXHTTPRangeConfig to](v17, "to");
      objc_release(v17);
      objc_release(v16);
      if ( v18 )
        goto LABEL_8;
    }
    else
    {
      objc_release(v16);
    }
    v19 = objc_retainAutoreleasedReturnValue(+[DLWXHTTPRangeConfig rangeWithFrom:to:](&OBJC_CLASS___DLWXHTTPRangeConfig, "rangeWithFrom:to:", 100, 1000));
    -[DLWXHTTPConfig setXPaddingBytes:](self, "setXPaddingBytes:", v19);
    objc_release(v19);
LABEL_8:
    -[DLWXHTTPConfig setXPaddingObfsMode:](
      self,
      "setXPaddingObfsMode:",
      ((__int64 (__fastcall *)(_QWORD *, const __CFString *, bool))v9[2])(
        v9,
        CFSTR("xPaddingObfsMode"),
        -[DLWXHTTPConfig xPaddingObfsMode](self, "xPaddingObfsMode")));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingKey](self, "xPaddingKey"));
    v21 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("xPaddingKey"),
                                                   v20));
    -[DLWXHTTPConfig setXPaddingKey:](self, "setXPaddingKey:", v21);
    objc_release(v21);
    objc_release(v20);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingHeader](self, "xPaddingHeader"));
    v23 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("xPaddingHeader"),
                                                   v22));
    -[DLWXHTTPConfig setXPaddingHeader:](self, "setXPaddingHeader:", v23);
    objc_release(v23);
    objc_release(v22);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingPlacement](self, "xPaddingPlacement"));
    v25 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *, NSSet *))v12[2])(
                                                   v12,
                                                   CFSTR("xPaddingPlacement"),
                                                   v24,
                                                   v102));
    -[DLWXHTTPConfig setXPaddingPlacement:](self, "setXPaddingPlacement:", v25);
    objc_release(v25);
    objc_release(v24);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xPaddingMethod](self, "xPaddingMethod"));
    v27 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *, NSSet *))v12[2])(
                                                   v12,
                                                   CFSTR("xPaddingMethod"),
                                                   v26,
                                                   v101));
    -[DLWXHTTPConfig setXPaddingMethod:](self, "setXPaddingMethod:", v27);
    objc_release(v27);
    objc_release(v26);
    v28 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](self, "uplinkHTTPMethod"));
    v29 = (NSString *)objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                               v13,
                                                               CFSTR("uplinkHTTPMethod"),
                                                               v28));
    objc_release(v28);
    v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkHTTPMethod](self, "uplinkHTTPMethod"));
    objc_release(v30);
    if ( v29 != v30 )
    {
      v31 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v29, "uppercaseString"));
      -[DLWXHTTPConfig setUplinkHTTPMethod:](self, "setUplinkHTTPMethod:", v31);
      objc_release(v31);
    }
    v98 = v29;
    v32 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionPlacement](self, "sessionPlacement"));
    v33 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *, NSSet *))v12[2])(
                                                   v12,
                                                   CFSTR("sessionPlacement"),
                                                   v32,
                                                   v100));
    -[DLWXHTTPConfig setSessionPlacement:](self, "setSessionPlacement:", v33);
    objc_release(v33);
    objc_release(v32);
    v34 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionKey](self, "sessionKey"));
    v35 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("sessionKey"),
                                                   v34));
    -[DLWXHTTPConfig setSessionKey:](self, "setSessionKey:", v35);
    objc_release(v35);
    objc_release(v34);
    v36 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionTable](self, "sessionTable"));
    v37 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("sessionTable"),
                                                   v36));
    -[DLWXHTTPConfig setSessionTable:](self, "setSessionTable:", v37);
    objc_release(v37);
    objc_release(v36);
    v38 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionLength](self, "sessionLength"));
    v39 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("sessionLength"),
                                                   v38));
    -[DLWXHTTPConfig setSessionLength:](self, "setSessionLength:", v39);
    objc_release(v39);
    objc_release(v38);
    v40 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqPlacement](self, "seqPlacement"));
    v41 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *, NSSet *))v12[2])(
                                                   v12,
                                                   CFSTR("seqPlacement"),
                                                   v40,
                                                   v100));
    -[DLWXHTTPConfig setSeqPlacement:](self, "setSeqPlacement:", v41);
    objc_release(v41);
    objc_release(v40);
    v42 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqKey](self, "seqKey"));
    v43 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("seqKey"),
                                                   v42));
    -[DLWXHTTPConfig setSeqKey:](self, "setSeqKey:", v43);
    objc_release(v43);
    objc_release(v42);
    v44 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](self, "uplinkDataPlacement"));
    v45 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *, NSSet *))v12[2])(
                                                   v12,
                                                   CFSTR("uplinkDataPlacement"),
                                                   v44,
                                                   v99));
    -[DLWXHTTPConfig setUplinkDataPlacement:](self, "setUplinkDataPlacement:", v45);
    objc_release(v45);
    objc_release(v44);
    v46 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataKey](self, "uplinkDataKey"));
    v47 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, NSString *))v13[2])(
                                                   v13,
                                                   CFSTR("uplinkDataKey"),
                                                   v46));
    -[DLWXHTTPConfig setUplinkDataKey:](self, "setUplinkDataKey:", v47);
    objc_release(v47);
    objc_release(v46);
    v48 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkChunkSize](self, "uplinkChunkSize"));
    v49 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("uplinkChunkSize"),
                                                   v48));
    -[DLWXHTTPConfig setUplinkChunkSize:](self, "setUplinkChunkSize:", v49);
    objc_release(v49);
    objc_release(v48);
    -[DLWXHTTPConfig setNoGRPCHeader:](
      self,
      "setNoGRPCHeader:",
      ((__int64 (__fastcall *)(_QWORD *, const __CFString *, bool))v9[2])(
        v9,
        CFSTR("noGRPCHeader"),
        -[DLWXHTTPConfig noGRPCHeader](self, "noGRPCHeader")));
    v50 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig scMaxEachPostBytes](self, "scMaxEachPostBytes"));
    v51 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("scMaxEachPostBytes"),
                                                   v50));
    -[DLWXHTTPConfig setScMaxEachPostBytes:](self, "setScMaxEachPostBytes:", v51);
    objc_release(v51);
    objc_release(v50);
    v52 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig scMinPostsIntervalMs](self, "scMinPostsIntervalMs"));
    v53 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("scMinPostsIntervalMs"),
                                                   v52));
    -[DLWXHTTPConfig setScMinPostsIntervalMs:](self, "setScMinPostsIntervalMs:", v53);
    objc_release(v53);
    objc_release(v52);
    v54 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v55 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPXmuxConfig maxConcurrency](v54, "maxConcurrency"));
    v56 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("maxConcurrency"),
                                                   v55));
    v57 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setMaxConcurrency:](v57, "setMaxConcurrency:", v56);
    objc_release(v57);
    objc_release(v56);
    objc_release(v55);
    objc_release(v54);
    v58 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v59 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPXmuxConfig maxConnections](v58, "maxConnections"));
    v60 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("maxConnections"),
                                                   v59));
    v61 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setMaxConnections:](v61, "setMaxConnections:", v60);
    objc_release(v61);
    objc_release(v60);
    objc_release(v59);
    objc_release(v58);
    v62 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v63 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPXmuxConfig cMaxReuseTimes](v62, "cMaxReuseTimes"));
    v64 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("cMaxReuseTimes"),
                                                   v63));
    v65 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setCMaxReuseTimes:](v65, "setCMaxReuseTimes:", v64);
    objc_release(v65);
    objc_release(v64);
    objc_release(v63);
    objc_release(v62);
    v66 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v67 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPXmuxConfig hMaxRequestTimes](v66, "hMaxRequestTimes"));
    v68 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("hMaxRequestTimes"),
                                                   v67));
    v69 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setHMaxRequestTimes:](v69, "setHMaxRequestTimes:", v68);
    objc_release(v69);
    objc_release(v68);
    objc_release(v67);
    objc_release(v66);
    v70 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v71 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPXmuxConfig hMaxReusableSecs](v70, "hMaxReusableSecs"));
    v72 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, DLWXHTTPRangeConfig *))v10[2])(
                                                   v10,
                                                   CFSTR("hMaxReusableSecs"),
                                                   v71));
    v73 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setHMaxReusableSecs:](v73, "setHMaxReusableSecs:", v72);
    objc_release(v73);
    objc_release(v72);
    objc_release(v71);
    objc_release(v70);
    v74 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    v75 = ((__int64 (__fastcall *)(_QWORD *, const __CFString *, signed __int64))v103[2])(
            v103,
            CFSTR("hKeepAlivePeriod"),
            -[DLWXHTTPXmuxConfig hKeepAlivePeriod](v74, "hKeepAlivePeriod"));
    v76 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig xmux](self, "xmux"));
    -[DLWXHTTPXmuxConfig setHKeepAlivePeriod:](v76, "setHKeepAlivePeriod:", v75);
    objc_release(v76);
    objc_release(v74);
    if ( -[DLWXHTTPConfig mode](self, "mode") != 2 )
    {
      v77 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, const __CFString *))v13[2])(
                                                     v13,
                                                     CFSTR("downloadTargetHost"),
                                                     &stru_100735290));
      -[DLWXHTTPConfig setDownloadTargetHost:](self, "setDownloadTargetHost:", v77);
      objc_release(v77);
      v78 = ((__int64 (__fastcall *)(_QWORD *, const __CFString *, _QWORD))v103[2])(
              v103,
              CFSTR("downloadTargetPort"),
              0);
      if ( (unsigned __int64)(v78 - 1) >= 0xFFFF )
        v79 = 0;
      else
        v79 = v78;
      -[DLWXHTTPConfig setDownloadTargetPort:](self, "setDownloadTargetPort:", v79);
      v80 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, const __CFString *))v13[2])(
                                                     v13,
                                                     CFSTR("downloadServerName"),
                                                     &stru_100735290));
      -[DLWXHTTPConfig setDownloadServerName:](self, "setDownloadServerName:", v80);
      objc_release(v80);
      v81 = objc_retainAutoreleasedReturnValue((id)((__int64 (__fastcall *)(_QWORD *, const __CFString *, const __CFString *))v13[2])(
                                                     v13,
                                                     CFSTR("downloadHTTPHost"),
                                                     &stru_100735290));
      -[DLWXHTTPConfig setDownloadHTTPHost:](self, "setDownloadHTTPHost:", v81);
      objc_release(v81);
    }
    if ( -[DLWXHTTPConfig mode](self, "mode") )
    {
      v82 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](self, "uplinkDataPlacement"));
      if ( -[NSString isEqualToString:](v82, "isEqualToString:", CFSTR("cookie")) )
      {
        objc_release(v82);
      }
      else
      {
        v83 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](self, "uplinkDataPlacement"));
        v84 = -[NSString isEqualToString:](v83, "isEqualToString:", CFSTR("header"));
        objc_release(v83);
        objc_release(v82);
        if ( !v84 )
          goto LABEL_20;
      }
      -[DLWXHTTPConfig setUplinkDataPlacement:](self, "setUplinkDataPlacement:", CFSTR("auto"));
    }
LABEL_20:
    v85 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionPlacement](self, "sessionPlacement"));
    if ( !-[NSString isEqualToString:](v85, "isEqualToString:", CFSTR("path")) )
    {
      v86 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionKey](self, "sessionKey"));
      v87 = -[NSString length](v86, "length");
      objc_release(v86);
      objc_release(v85);
      if ( v87 )
        goto LABEL_27;
      v85 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig sessionPlacement](self, "sessionPlacement"));
      if ( -[NSString isEqualToString:](v85, "isEqualToString:", CFSTR("header")) )
        v88 = CFSTR("X-Session");
      else
        v88 = CFSTR("x_session");
      -[DLWXHTTPConfig setSessionKey:](self, "setSessionKey:", v88);
    }
    objc_release(v85);
LABEL_27:
    v89 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqPlacement](self, "seqPlacement"));
    if ( !-[NSString isEqualToString:](v89, "isEqualToString:", CFSTR("path")) )
    {
      v90 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqKey](self, "seqKey"));
      v91 = -[NSString length](v90, "length");
      objc_release(v90);
      objc_release(v89);
      if ( v91 )
        goto LABEL_34;
      v89 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig seqPlacement](self, "seqPlacement"));
      if ( -[NSString isEqualToString:](v89, "isEqualToString:", CFSTR("header")) )
        v92 = CFSTR("X-Seq");
      else
        v92 = CFSTR("x_seq");
      -[DLWXHTTPConfig setSeqKey:](self, "setSeqKey:", v92);
    }
    objc_release(v89);
LABEL_34:
    v93 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](self, "uplinkDataPlacement"));
    if ( -[NSString isEqualToString:](v93, "isEqualToString:", CFSTR("body")) )
    {
      v94 = v98;
    }
    else
    {
      v95 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataKey](self, "uplinkDataKey"));
      v96 = -[NSString length](v95, "length");
      objc_release(v95);
      objc_release(v93);
      v94 = v98;
      if ( v96 )
      {
LABEL_42:
        objc_release(v94);
        objc_release(v103);
        objc_release(v105);
        objc_release(v12);
        objc_release(v107);
        objc_release(v10);
        objc_release(v109);
        objc_release(v9);
        objc_release(v111);
        objc_release(v13);
        objc_release(v113);
        objc_release(v99);
        objc_release(v100);
        objc_release(v101);
        objc_release(v102);
        goto LABEL_43;
      }
      v93 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig uplinkDataPlacement](self, "uplinkDataPlacement"));
      if ( -[NSString isEqualToString:](v93, "isEqualToString:", CFSTR("cookie")) )
        v97 = CFSTR("x_data");
      else
        v97 = CFSTR("X-Data");
      -[DLWXHTTPConfig setUplinkDataKey:](self, "setUplinkDataKey:", v97);
    }
    objc_release(v93);
    goto LABEL_42;
  }
LABEL_43:
  objc_release(v4);
}
