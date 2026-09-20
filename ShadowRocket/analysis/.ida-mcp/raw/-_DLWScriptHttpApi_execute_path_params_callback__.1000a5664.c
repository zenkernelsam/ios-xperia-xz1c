// -[DLWScriptHttpApi execute:path:params:callback:] @ 0x1000a5664
void __cdecl -[DLWScriptHttpApi execute:path:params:callback:](
        DLWScriptHttpApi *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x21
  id v12; // x25
  void *v13; // x20
  NSCharacterSet *v14; // x24
  void *v15; // x22
  DLWPacketTunnelProvider *v16; // x23
  NSNumber *v17; // x0
  DLWRuleManager *v18; // x23
  NSNumber *v19; // x24
  NSNumber *v20; // x23
  _QWORD *v21; // x2
  _QWORD *v22; // x3
  NSDictionary *v23; // x25
  NSNumber *v24; // x23
  NSNumber **v25; // x2
  const __CFString **v26; // x3
  DLWNetworkUsage *v27; // x23
  DLWDNSContext *v28; // x23
  DLWDNSContext *v29; // x23
  __CFString *v30; // x0
  __CFString *v31; // x24
  NSNumber *v32; // x24
  DLWRuleManager *v33; // x25
  NSDictionary *v34; // x24
  id v35; // x0
  NSNumber *v36; // x25
  NSNumber **v37; // x2
  const __CFString **v38; // x3
  __int64 v39; // x4
  NSDictionary *v40; // x0
  DLWRuleManager *v41; // x24
  NSNumber *v42; // x24
  NSNumber **v43; // x2
  const __CFString **v44; // x3
  __int64 v45; // x4
  __CFString *v46; // x0
  __CFString *v47; // x25
  __CFString *v48; // x24
  __CFString *v49; // x0
  __CFString *v50; // x26
  __CFString *v51; // x25
  __CFString *v52; // x0
  __CFString *v53; // x28
  __CFString *v54; // x26
  __CFString *v55; // x28
  NSNumber *v56; // x24
  NSUUID *v57; // x26
  NSString *v58; // x25
  NSDictionary *v59; // x28
  id v60; // x27
  __int64 v61; // x1
  void *v62; // x28
  void *v63; // x24
  NSMutableDictionary *v64; // x23
  void *v65; // x25
  DLWRuleManager *v66; // x23
  _BOOL8 v67; // x24
  DLWRuleManager *v68; // x23
  _BOOL8 v69; // x24
  __int64 v70; // x4
  NSDictionary *v71; // x26
  void *v72; // x23
  void *v73; // x24
  DLWRuleManager *v74; // x23
  _BOOL8 v75; // x24
  NSDictionary *v76; // x25
  NSDictionary **v77; // x2
  const __CFString **v78; // x3
  __int64 v79; // x4
  void *v80; // x23
  void *v81; // x24
  __CFString *v82; // x0
  __CFString *v83; // x24
  NSNumber *v84; // x24
  DLWRuleManager *v85; // x25
  NSNumber *v86; // x0
  const __CFString *v87; // x9
  void *v88; // x23
  void *v89; // x24
  DLWRuleManager *v90; // x24
  __CFString *v91; // x0
  __CFString *v92; // x25
  NSDictionary *v93; // x25
  DLWRuleManager *v94; // x26
  NSDictionary **v95; // x2
  const __CFString **v96; // x3
  DLWRuleManager *v97; // x24
  id v98; // x24
  NSDictionary *v99; // x25
  NSNumber *v100; // x24
  NSDictionary *v101; // x26
  NSDictionary *v102; // x27
  __CFString *v103; // [xsp+8h] [xbp-3C8h]
  NSNumber *v104; // [xsp+10h] [xbp-3C0h]
  __CFString *v105; // [xsp+18h] [xbp-3B8h]
  _QWORD v106[5]; // [xsp+20h] [xbp-3B0h] BYREF
  id v107; // [xsp+48h] [xbp-388h]
  _QWORD v108[4]; // [xsp+50h] [xbp-380h] BYREF
  NSNumber *v109; // [xsp+70h] [xbp-360h]
  _QWORD v110[4]; // [xsp+78h] [xbp-358h] BYREF
  NSNumber *v111; // [xsp+98h] [xbp-338h]
  _QWORD v112[2]; // [xsp+A0h] [xbp-330h] BYREF
  _QWORD v113[2]; // [xsp+B0h] [xbp-320h] BYREF
  _QWORD v114[3]; // [xsp+C0h] [xbp-310h] BYREF
  _QWORD v115[3]; // [xsp+D8h] [xbp-2F8h] BYREF
  const __CFString *v116; // [xsp+F0h] [xbp-2E0h] BYREF
  NSDictionary *v117; // [xsp+F8h] [xbp-2D8h] BYREF
  _QWORD v118[2]; // [xsp+100h] [xbp-2D0h] BYREF
  _QWORD v119[2]; // [xsp+110h] [xbp-2C0h] BYREF
  const __CFString *v120; // [xsp+120h] [xbp-2B0h] BYREF
  NSDictionary *v121; // [xsp+128h] [xbp-2A8h] BYREF
  const __CFString *v122; // [xsp+130h] [xbp-2A0h] BYREF
  NSDictionary *v123; // [xsp+138h] [xbp-298h] BYREF
  const __CFString *v124; // [xsp+140h] [xbp-290h] BYREF
  NSDictionary *v125; // [xsp+148h] [xbp-288h] BYREF
  const __CFString *v126; // [xsp+150h] [xbp-280h] BYREF
  NSNumber *v127; // [xsp+158h] [xbp-278h] BYREF
  _QWORD v128[2]; // [xsp+160h] [xbp-270h] BYREF
  _QWORD v129[2]; // [xsp+170h] [xbp-260h] BYREF
  const __CFString *v130; // [xsp+180h] [xbp-250h] BYREF
  NSNumber *v131; // [xsp+188h] [xbp-248h] BYREF
  const __CFString *v132; // [xsp+190h] [xbp-240h] BYREF
  NSNumber *v133; // [xsp+198h] [xbp-238h] BYREF
  const __CFString *v134; // [xsp+1A0h] [xbp-230h] BYREF
  NSNumber *v135; // [xsp+1A8h] [xbp-228h] BYREF
  const __CFString *v136; // [xsp+1B0h] [xbp-220h] BYREF
  NSNumber *v137; // [xsp+1B8h] [xbp-218h] BYREF
  const __CFString *v138; // [xsp+1C0h] [xbp-210h] BYREF
  NSNumber *v139; // [xsp+1C8h] [xbp-208h] BYREF
  const __CFString *v140; // [xsp+1D0h] [xbp-200h] BYREF
  NSNumber *v141; // [xsp+1D8h] [xbp-1F8h] BYREF
  const __CFString *v142; // [xsp+1E0h] [xbp-1F0h] BYREF
  NSNumber *v143; // [xsp+1E8h] [xbp-1E8h] BYREF
  const __CFString *v144; // [xsp+1F0h] [xbp-1E0h] BYREF
  NSDictionary *v145; // [xsp+1F8h] [xbp-1D8h] BYREF
  const __CFString *v146; // [xsp+200h] [xbp-1D0h] BYREF
  NSNumber *v147; // [xsp+208h] [xbp-1C8h] BYREF
  _QWORD v148[2]; // [xsp+210h] [xbp-1C0h] BYREF
  _QWORD v149[2]; // [xsp+220h] [xbp-1B0h] BYREF
  const __CFString *v150; // [xsp+230h] [xbp-1A0h] BYREF
  NSNumber *v151; // [xsp+238h] [xbp-198h] BYREF
  _QWORD v152[5]; // [xsp+240h] [xbp-190h] BYREF
  _QWORD v153[5]; // [xsp+268h] [xbp-168h] BYREF
  const __CFString *v154; // [xsp+290h] [xbp-140h] BYREF
  NSNumber *v155; // [xsp+298h] [xbp-138h] BYREF
  const __CFString *v156; // [xsp+2A0h] [xbp-130h] BYREF
  NSNumber *v157; // [xsp+2A8h] [xbp-128h] BYREF
  const __CFString *v158; // [xsp+2B0h] [xbp-120h] BYREF
  NSNumber *v159; // [xsp+2B8h] [xbp-118h] BYREF
  _QWORD v160[2]; // [xsp+2C0h] [xbp-110h] BYREF
  _QWORD v161[2]; // [xsp+2D0h] [xbp-100h] BYREF
  const __CFString *v162; // [xsp+2E0h] [xbp-F0h] BYREF
  NSNumber *v163; // [xsp+2E8h] [xbp-E8h] BYREF
  const __CFString *v164; // [xsp+2F0h] [xbp-E0h] BYREF
  NSNumber *v165; // [xsp+2F8h] [xbp-D8h] BYREF
  const __CFString *v166; // [xsp+300h] [xbp-D0h] BYREF
  NSNumber *v167; // [xsp+308h] [xbp-C8h] BYREF
  const __CFString *v168; // [xsp+310h] [xbp-C0h] BYREF
  NSNumber *v169; // [xsp+318h] [xbp-B8h] BYREF
  const __CFString *v170; // [xsp+320h] [xbp-B0h] BYREF
  NSNumber *v171; // [xsp+328h] [xbp-A8h] BYREF
  const __CFString *v172; // [xsp+330h] [xbp-A0h] BYREF
  NSNumber *v173; // [xsp+338h] [xbp-98h] BYREF
  _QWORD v174[2]; // [xsp+340h] [xbp-90h] BYREF
  _QWORD v175[2]; // [xsp+350h] [xbp-80h] BYREF
  const __CFString *v176; // [xsp+360h] [xbp-70h] BYREF
  NSNumber *v177; // [xsp+368h] [xbp-68h] BYREF

  v10 = objc_retain(a5);
  v11 = objc_retain(a6);
  v12 = objc_retain(a4);
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "uppercaseString"));
  v14 = objc_retainAutoreleasedReturnValue(
          +[NSCharacterSet characterSetWithCharactersInString:](
            &OBJC_CLASS___NSCharacterSet,
            "characterSetWithCharactersInString:",
            CFSTR("/")));
  v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v14));
  objc_release(v12);
  objc_release(v14);
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/stop")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
      v110[0] = _NSConcreteStackBlock;
      v110[1] = 3254779904LL;
      v110[2] = sub_1000A6C00;
      v110[3] = &unk_100718508;
      v111 = (NSNumber *)objc_retain(v11);
      -[DLWPacketTunnelProvider stopTunnelWithReason:completionHandler:](
        v16,
        "stopTunnelWithReason:completionHandler:",
        1,
        v110);
      objc_release(v16);
      v17 = v111;
      goto LABEL_39;
    }
    v176 = CFSTR("error");
    v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v177 = v24;
    v25 = &v177;
    v26 = &v176;
    goto LABEL_34;
  }
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/events")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v19 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager allEventScripts](v18, "allEventScripts"));
      objc_release(v18);
      v174[0] = CFSTR("error");
      v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v174[1] = CFSTR("events");
      v175[0] = v20;
      v175[1] = v19;
      v21 = v175;
      v22 = v174;
LABEL_7:
      v23 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v21,
                v22,
                2));
      (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v23);
      objc_release(v23);
      objc_release(v20);
      v17 = v19;
      goto LABEL_39;
    }
    v172 = CFSTR("error");
    v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v173 = v24;
    v25 = &v173;
    v26 = &v172;
    goto LABEL_34;
  }
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/traffic")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
    {
      v27 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      v108[0] = _NSConcreteStackBlock;
      v108[1] = 3254779904LL;
      v108[2] = sub_1000A6CC8;
      v108[3] = &unk_10071A640;
      v109 = (NSNumber *)objc_retain(v11);
      -[DLWNetworkUsage readWithBlock:](v27, "readWithBlock:", v108);
      objc_release(v27);
      v17 = v109;
      goto LABEL_39;
    }
    v170 = CFSTR("error");
    v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v171 = v24;
    v25 = &v171;
    v26 = &v170;
    goto LABEL_34;
  }
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/log/level")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
    {
      v168 = CFSTR("error");
      v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v169 = v24;
      v25 = &v169;
      v26 = &v168;
    }
    else
    {
      v166 = CFSTR("error");
      v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      v167 = v24;
      v25 = &v167;
      v26 = &v166;
    }
    goto LABEL_34;
  }
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/dns/flush")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
    {
      v28 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      -[DLWDNSContext removeCacheObjects](v28, "removeCacheObjects");
      objc_release(v28);
      v164 = CFSTR("error");
      v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v165 = v24;
      v25 = &v165;
      v26 = &v164;
    }
    else
    {
      v162 = CFSTR("error");
      v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      v163 = v24;
      v25 = &v163;
      v26 = &v162;
    }
    goto LABEL_34;
  }
  if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/dns")) )
  {
    if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
    {
      v29 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v19 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext cacheObjects](v29, "cacheObjects"));
      objc_release(v29);
      v160[0] = CFSTR("error");
      v20 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v160[1] = CFSTR("caches");
      v161[0] = v20;
      v161[1] = v19;
      v21 = v161;
      v22 = v160;
      goto LABEL_7;
    }
    v158 = CFSTR("error");
    v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v159 = v24;
    v25 = &v159;
    v26 = &v158;
LABEL_34:
    v39 = 1;
LABEL_35:
    v34 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v25,
              v26,
              v39));
    (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v34);
LABEL_36:
    v40 = v34;
LABEL_37:
    objc_release(v40);
LABEL_38:
    v17 = v24;
    goto LABEL_39;
  }
  if ( !(unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/scripting/evaluate")) )
  {
    if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/scripting")) )
    {
      if ( !(unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
      {
        v142 = CFSTR("error");
        v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        v143 = v24;
        v25 = &v143;
        v26 = &v142;
        goto LABEL_34;
      }
      v41 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v24 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager allScripts](v41, "allScripts"));
      objc_release(v41);
      if ( v24 )
      {
        v148[0] = CFSTR("error");
        v42 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
        v148[1] = CFSTR("scripts");
        v149[0] = v42;
        v149[1] = v24;
        v43 = (NSNumber **)v149;
        v44 = (const __CFString **)v148;
        v45 = 2;
      }
      else
      {
        v146 = CFSTR("error");
        v42 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        v147 = v42;
        v43 = &v147;
        v44 = &v146;
        v45 = 1;
      }
      v76 = objc_retainAutoreleasedReturnValue(
              +[NSDictionary dictionaryWithObjects:forKeys:count:](
                &OBJC_CLASS___NSDictionary,
                "dictionaryWithObjects:forKeys:count:",
                v43,
                v44,
                v45));
      (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v76);
      objc_release(v76);
      objc_release(v42);
      v144 = CFSTR("error");
      v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v145 = v34;
      v77 = &v145;
      v78 = &v144;
    }
    else
    {
      if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/features/mitm")) )
      {
        if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
        {
          v66 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v67 = -[DLWRuleManager mitmEnable](v66, "mitmEnable");
          objc_release(v66);
          v140 = CFSTR("enabled");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v67));
          v141 = v24;
          v25 = &v141;
          v26 = &v140;
        }
        else
        {
          if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
          {
            v72 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("enabled")));
            v73 = objc_msgSend(v72, "boolValue");
            objc_release(v72);
            v24 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
            -[NSNumber setMitmEnable:](v24, "setMitmEnable:", v73);
            goto LABEL_38;
          }
          v138 = CFSTR("error");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          v139 = v24;
          v25 = &v139;
          v26 = &v138;
        }
        goto LABEL_34;
      }
      if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/features/rewrite")) )
      {
        if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
        {
          v68 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v69 = -[DLWRuleManager rewriteEnable](v68, "rewriteEnable");
          objc_release(v68);
          v136 = CFSTR("enabled");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v69));
          v137 = v24;
          v25 = &v137;
          v26 = &v136;
        }
        else
        {
          if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
          {
            v80 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("enabled")));
            v81 = objc_msgSend(v80, "boolValue");
            objc_release(v80);
            v24 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
            -[NSNumber setRewriteEnable:](v24, "setRewriteEnable:", v81);
            goto LABEL_38;
          }
          v134 = CFSTR("error");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          v135 = v24;
          v25 = &v135;
          v26 = &v134;
        }
        goto LABEL_34;
      }
      if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/features/scripting")) )
      {
        if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
        {
          v74 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v75 = -[DLWRuleManager scriptingEnable](v74, "scriptingEnable");
          objc_release(v74);
          v132 = CFSTR("enabled");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", v75));
          v133 = v24;
          v25 = &v133;
          v26 = &v132;
        }
        else
        {
          if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
          {
            v88 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("enabled")));
            v89 = objc_msgSend(v88, "boolValue");
            objc_release(v88);
            v24 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
            -[NSNumber setScriptingEnable:](v24, "setScriptingEnable:", v89);
            goto LABEL_38;
          }
          v130 = CFSTR("error");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          v131 = v24;
          v25 = &v131;
          v26 = &v130;
        }
        goto LABEL_34;
      }
      if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/policy_groups/select")) )
      {
        v82 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("group_name")));
        v83 = v82;
        if ( !v82 )
          v82 = &stru_100735290;
        v24 = objc_retain(v82);
        objc_release(v83);
        if ( -[NSNumber length](v24, "length") )
        {
          v84 = objc_retainAutoreleasedReturnValue(-[NSNumber stringByRemovingPercentEncoding](v24, "stringByRemovingPercentEncoding"));
          objc_release(v24);
          v24 = v84;
        }
        if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
        {
          v85 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v34 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGroupWithName:](v85, "lookupGroupWithName:", v24));
          objc_release(v85);
          if ( v34 )
          {
            v128[0] = CFSTR("policy");
            v86 = objc_retainAutoreleasedReturnValue(-[NSDictionary policy](v34, "policy"));
            v36 = v86;
            if ( v86 )
              v87 = (const __CFString *)v86;
            else
              v87 = &stru_100735290;
            v128[1] = CFSTR("name");
            v129[0] = v87;
            v129[1] = v24;
            v37 = (NSNumber **)v129;
            v38 = (const __CFString **)v128;
            v70 = 2;
            goto LABEL_64;
          }
          v126 = CFSTR("error");
          v36 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          v127 = v36;
          v37 = &v127;
          v38 = &v126;
LABEL_63:
          v70 = 1;
LABEL_64:
          v71 = objc_retainAutoreleasedReturnValue(
                  +[NSDictionary dictionaryWithObjects:forKeys:count:](
                    &OBJC_CLASS___NSDictionary,
                    "dictionaryWithObjects:forKeys:count:",
                    v37,
                    v38,
                    v70));
          (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v71);
LABEL_65:
          objc_release(v71);
LABEL_75:
          objc_release(v36);
          goto LABEL_36;
        }
        if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
        {
          v91 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("policy")));
          v92 = v91;
          if ( !v91 )
            v91 = &stru_100735290;
          v34 = objc_retain(v91);
          objc_release(v92);
          if ( -[NSDictionary length](v34, "length") )
          {
            v93 = objc_retainAutoreleasedReturnValue(-[NSDictionary stringByRemovingPercentEncoding](v34, "stringByRemovingPercentEncoding"));
            objc_release(v34);
            v34 = v93;
          }
          v94 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
          v36 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGroupWithName:](v94, "lookupGroupWithName:", v24));
          objc_release(v94);
          if ( v36 )
          {
            v124 = CFSTR("error");
            v71 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithInt:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithInt:",
                      (unsigned int)-[NSNumber selectPolicy:](v36, "selectPolicy:", v34) ^ 1));
            v125 = v71;
            v95 = &v125;
            v96 = &v124;
          }
          else
          {
            v122 = CFSTR("error");
            v71 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
            v123 = v71;
            v95 = &v123;
            v96 = &v122;
          }
          v102 = objc_retainAutoreleasedReturnValue(
                   +[NSDictionary dictionaryWithObjects:forKeys:count:](
                     &OBJC_CLASS___NSDictionary,
                     "dictionaryWithObjects:forKeys:count:",
                     v95,
                     v96,
                     1));
          (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v102);
          objc_release(v102);
          goto LABEL_65;
        }
        v120 = CFSTR("error");
        v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        v121 = v34;
        v77 = &v121;
        v78 = &v120;
      }
      else
      {
        if ( !(unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/policy_groups")) )
        {
          if ( (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("v1/policies")) )
          {
            v97 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
            v24 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager allPolicyGroupNames](v97, "allPolicyGroupNames"));
            objc_release(v97);
            v98 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
            v99 = objc_retainAutoreleasedReturnValue(objc_msgSend(v98, "serverNames"));
            objc_release(v98);
            v114[0] = CFSTR("error");
            v100 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
            v115[0] = v100;
            v115[1] = v24;
            v114[1] = CFSTR("policy-groups");
            v114[2] = CFSTR("proxies");
            v115[2] = v99;
            v101 = objc_retainAutoreleasedReturnValue(
                     +[NSDictionary dictionaryWithObjects:forKeys:count:](
                       &OBJC_CLASS___NSDictionary,
                       "dictionaryWithObjects:forKeys:count:",
                       v115,
                       v114,
                       3));
            (*((void (__fastcall **)(id, NSDictionary *))v11 + 2))(v11, v101);
            objc_release(v101);
            objc_release(v100);
            v40 = v99;
            goto LABEL_37;
          }
          v112[0] = CFSTR("error");
          v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
          v112[1] = CFSTR("message");
          v113[0] = v24;
          v113[1] = CFSTR("Not Found");
          v25 = (NSNumber **)v113;
          v26 = (const __CFString **)v112;
          v39 = 2;
          goto LABEL_35;
        }
        v90 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v24 = (NSNumber *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager allPolicyGroups](v90, "allPolicyGroups"));
        objc_release(v90);
        if ( v24 )
        {
          v118[0] = CFSTR("error");
          v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
          v118[1] = CFSTR("groups");
          v119[0] = v34;
          v119[1] = v24;
          v77 = (NSDictionary **)v119;
          v78 = (const __CFString **)v118;
          v79 = 2;
          goto LABEL_74;
        }
        v116 = CFSTR("error");
        v34 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        v117 = v34;
        v77 = &v117;
        v78 = &v116;
      }
    }
    v79 = 1;
LABEL_74:
    v36 = objc_retainAutoreleasedReturnValue(
            +[NSDictionary dictionaryWithObjects:forKeys:count:](
              &OBJC_CLASS___NSDictionary,
              "dictionaryWithObjects:forKeys:count:",
              v77,
              v78,
              v79));
    (*((void (__fastcall **)(id, NSNumber *))v11 + 2))(v11, v36);
    goto LABEL_75;
  }
  if ( (unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("GET")) )
  {
    v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("script_name")));
    v31 = v30;
    if ( !v30 )
      v30 = &stru_100735290;
    v24 = objc_retain(v30);
    objc_release(v31);
    if ( -[NSNumber length](v24, "length") )
    {
      v32 = objc_retainAutoreleasedReturnValue(-[NSNumber stringByRemovingPercentEncoding](v24, "stringByRemovingPercentEncoding"));
      objc_release(v24);
      v24 = v32;
    }
    v33 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v34 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupCronScriptWithName:](v33, "lookupCronScriptWithName:", v24));
    objc_release(v33);
    if ( v34 )
    {
      v35 = objc_unsafeClaimAutoreleasedReturnValue(-[NSDictionary evaluate](v34, "evaluate"));
      v156 = CFSTR("error");
      v36 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      v157 = v36;
      v37 = &v157;
      v38 = &v156;
    }
    else
    {
      v154 = CFSTR("error");
      v36 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
      v155 = v36;
      v37 = &v155;
      v38 = &v154;
    }
    goto LABEL_63;
  }
  if ( !(unsigned int)objc_msgSend(v13, "isEqualToString:", CFSTR("POST")) )
  {
    v150 = CFSTR("error");
    v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
    v151 = v24;
    v25 = &v151;
    v26 = &v150;
    goto LABEL_34;
  }
  v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("timeout")));
  v47 = v46;
  if ( !v46 )
    v46 = CFSTR("30");
  v48 = objc_retain(v46);
  objc_release(v47);
  v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("script_text")));
  v50 = v49;
  if ( !v49 )
    v49 = &stru_100735290;
  v51 = objc_retain(v49);
  objc_release(v50);
  v52 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKeyedSubscript:", CFSTR("mock_type")));
  v53 = v52;
  if ( !v52 )
    v52 = CFSTR("cron");
  v54 = objc_retain(v52);
  objc_release(v53);
  if ( -[__CFString length](v51, "length") )
  {
    v55 = objc_retainAutoreleasedReturnValue(-[__CFString stringByRemovingPercentEncoding](v51, "stringByRemovingPercentEncoding"));
    objc_release(v51);
    v51 = v55;
  }
  v104 = (NSNumber *)v51;
  v105 = v48;
  v152[0] = CFSTR("type");
  v152[1] = CFSTR("code");
  v153[0] = v54;
  v153[1] = v51;
  v153[2] = v48;
  v152[2] = CFSTR("timeout");
  v152[3] = CFSTR("mock");
  v56 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
  v153[3] = v56;
  v152[4] = CFSTR("script-path");
  v103 = v54;
  v57 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
  v58 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v57, "UUIDString"));
  v153[4] = v58;
  v59 = objc_retainAutoreleasedReturnValue(
          +[NSDictionary dictionaryWithObjects:forKeys:count:](
            &OBJC_CLASS___NSDictionary,
            "dictionaryWithObjects:forKeys:count:",
            v153,
            v152,
            5));
  v60 = objc_retainAutoreleasedReturnValue(+[DLWScriptItem fromDictionary:](&OBJC_CLASS___DLWScriptItem, "fromDictionary:", v59));
  objc_release(v59);
  objc_release(v58);
  objc_release(v57);
  objc_release(v56);
  v62 = (void *)objc_opt_new(&OBJC_CLASS___DLWScriptMock, v61);
  objc_msgSend(v62, "setScript:", v60);
  v106[0] = _NSConcreteStackBlock;
  v106[1] = 3254779904LL;
  v106[2] = sub_1000A6DB4;
  v106[3] = &unk_10071A670;
  v106[4] = self;
  v107 = objc_retain(v11);
  v63 = objc_retainAutoreleasedReturnValue(objc_msgSend(v60, "evaluateWithDone:", v106));
  objc_msgSend(v62, "setMessage:", v63);
  v64 = objc_retainAutoreleasedReturnValue(-[DLWScriptHttpApi map](self, "map"));
  v65 = objc_retainAutoreleasedReturnValue(objc_msgSend(v63, "uuid"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v64, "setObject:forKeyedSubscript:", v62, v65);
  objc_release(v65);
  objc_release(v64);
  objc_release(v63);
  objc_release(v107);
  objc_release(v103);
  objc_release(v105);
  objc_release(v62);
  objc_release(v60);
  v17 = v104;
LABEL_39:
  objc_release(v17);
  objc_release(v11);
  objc_release(v10);
  objc_release(v15);
  objc_release(v13);
}
