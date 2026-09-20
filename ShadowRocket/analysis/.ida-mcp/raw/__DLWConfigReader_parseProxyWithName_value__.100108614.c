// +[DLWConfigReader parseProxyWithName:value:] @ 0x100108614
id __cdecl +[DLWConfigReader parseProxyWithName:value:](id a1, SEL a2, id a3, id a4)
{
  id v6; // x20
  void *v7; // x22
  void *v8; // x23
  int v9; // w28
  unsigned __int64 v10; // x21
  char v11; // w25
  void *v12; // x0
  int v13; // w26
  id v14; // x26
  id v15; // x21
  void *v16; // x21
  void *v17; // x19
  void *v18; // x23
  __CFString *v19; // x27
  const __CFString *v20; // x23
  void *v21; // x23
  void *v22; // x23
  NSArray *v23; // x24
  __CFString *v24; // x23
  __int64 v25; // x1
  void *v26; // x26
  char *v27; // x27
  const __CFString *v28; // x2
  unsigned __int64 v29; // x19
  id v30; // x23
  void *v31; // x28
  id v32; // x25
  NSNumber *v33; // x28
  __int64 v34; // x28
  const __CFString *v35; // x25
  __CFString *v36; // x22
  char *v37; // x0
  __CFString *v38; // x19
  char *v39; // x19
  const __CFString *v40; // x23
  void *v41; // x24
  __CFString *v42; // x25
  void *v43; // x24
  void *v44; // x0
  const __CFString *v45; // x2
  const __CFString *v46; // x3
  void *v47; // x0
  const __CFString *v48; // x2
  const __CFString *v49; // x3
  NSNumber *v50; // x22
  void *v51; // x0
  NSNumber *v52; // x2
  const __CFString *v53; // x3
  __int64 v54; // x2
  NSNumber *v55; // x22
  _BOOL8 v56; // x2
  void *v57; // x22
  void *v58; // x0
  void *v59; // x19
  void *v60; // x22
  void *v61; // x23
  unsigned int v62; // w22
  void *v63; // x0
  void *v64; // x19
  void *v65; // x22
  const __CFString *v66; // x2
  const __CFString *v67; // x19
  void *v68; // x22
  void *v69; // x22
  void *v70; // x22
  void *v71; // x19
  const __CFString *v72; // x19
  void *v73; // x22
  void *v74; // x22
  void *v75; // x19
  void *v76; // x19
  void *v77; // x19
  void *v78; // x19
  NSArray *v79; // x22
  void *v80; // x19
  NSArray *v81; // x22
  void *v82; // x0
  void *v83; // x23
  __int64 v84; // x27
  void *i; // x28
  __int64 v86; // x25
  void *v87; // x24
  void *v88; // x24
  NSData *v89; // x23
  void *v90; // x24
  void *v91; // x0
  void *v92; // x23
  const __CFString *v93; // x25
  void *v94; // x0
  void *v95; // x22
  __CFString *v96; // x19
  const __CFString *v97; // x3
  void *v98; // x0
  const __CFString *v99; // x2
  void *v100; // x22
  void *v101; // x22
  __int64 v102; // x2
  NSNumber *v103; // x19
  void *v104; // x19
  void *v105; // x0
  void *v106; // x22
  NSNumber *v107; // x23
  void *v108; // x19
  const __CFString *v109; // x0
  __CFString *v110; // x19
  const __CFString *v111; // x2
  void *v112; // x19
  const __CFString *v113; // x0
  __CFString *v114; // x19
  const __CFString *v115; // x2
  void *v116; // x19
  void *v117; // x19
  void *v118; // x22
  void *v119; // x0
  void *v120; // x19
  const __CFString *v121; // x0
  const __CFString *v122; // x19
  const __CFString *v123; // x2
  const __CFString *v124; // x3
  void *v125; // x19
  void *v126; // x19
  void *v127; // x0
  void *v128; // x19
  void *v129; // x22
  unsigned int v130; // w23
  const __CFString *v131; // x0
  __CFString *v132; // x19
  __CFString *v133; // x2
  void *v134; // x22
  void *v135; // x23
  __CFString *v136; // x22
  NSData *v137; // x23
  const __CFString *v138; // x0
  const __CFString *v139; // x24
  const __CFString *v140; // x2
  __CFString *v141; // x0
  __CFString *v142; // x0
  const __CFString *v143; // x0
  __CFString *v144; // x22
  const __CFString *v145; // x2
  const __CFString *v146; // x0
  void *v147; // x19
  void *v148; // x22
  id v149; // x23
  NSData *v150; // x24
  const __CFString *v151; // x0
  __CFString *v152; // x25
  const __CFString *v153; // x2
  NSData *v154; // x0
  void *v155; // x19
  unsigned int v156; // w22
  __CFString **v157; // x8
  void *v158; // x19
  unsigned int v159; // w22
  void *v160; // x0
  void *v161; // x22
  __CFString *v162; // x19
  __CFString *v163; // x0
  __CFString *v164; // x23
  void *v165; // x22
  __int64 v166; // x0
  void *v167; // x24
  id v168; // x25
  void *v169; // x0
  void *v170; // x19
  const __CFString *v171; // x0
  __CFString *v172; // x19
  const __CFString *v173; // x8
  const __CFString *v174; // x0
  __CFString *v175; // x22
  const __CFString *v176; // x8
  void *v177; // x23
  NSDictionary *v178; // x24
  NSDictionary *v179; // x0
  id v181; // [xsp+18h] [xbp-1F8h]
  void *v182; // [xsp+20h] [xbp-1F0h]
  __CFString *v183; // [xsp+30h] [xbp-1E0h]
  __CFString *v184; // [xsp+38h] [xbp-1D8h]
  NSArray *v185; // [xsp+40h] [xbp-1D0h]
  unsigned __int8 v186; // [xsp+4Ch] [xbp-1C4h]
  __int128 v187; // [xsp+50h] [xbp-1C0h] BYREF
  __int128 v188; // [xsp+60h] [xbp-1B0h]
  __int128 v189; // [xsp+70h] [xbp-1A0h]
  __int128 v190; // [xsp+80h] [xbp-190h]
  _QWORD v191[3]; // [xsp+90h] [xbp-180h] BYREF
  _QWORD v192[3]; // [xsp+A8h] [xbp-168h] BYREF
  _BYTE v193[128]; // [xsp+C0h] [xbp-150h] BYREF
  _QWORD v194[12]; // [xsp+140h] [xbp-D0h] BYREF
  _QWORD v195[2]; // [xsp+1A0h] [xbp-70h] BYREF

  v183 = (__CFString *)objc_retain(a3);
  v6 = objc_retain(objc_retain(a4));
  v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v8 = objc_retainAutoreleasedReturnValue(+[NSMutableString string](&OBJC_CLASS___NSMutableString, "string"));
  if ( objc_msgSend(v6, "length") )
  {
    v9 = 0;
    v10 = 0;
    v11 = 0;
    do
    {
      v12 = objc_msgSend(v6, "characterAtIndex:", v10);
      v13 = (int)v12;
      if ( (v11 & 1) != 0 )
        goto LABEL_9;
      if ( (_DWORD)v12 == 92 )
      {
        objc_msgSend(v8, "appendFormat:", CFSTR("%C"), 92);
        v11 = 1;
      }
      else
      {
        if ( v9 )
        {
          if ( (_DWORD)v12 == v9 )
            v9 = 0;
LABEL_9:
          objc_msgSend(v8, "appendFormat:", CFSTR("%C"), v12);
          v11 = 0;
          goto LABEL_10;
        }
        if ( (_DWORD)v12 != 34 )
        {
          if ( (_DWORD)v12 == 44 )
          {
            v14 = objc_retainAutoreleasedReturnValue((id)sub_10010A4C8(v8));
            objc_msgSend(v7, "addObject:", v14);
            objc_release(v14);
            objc_msgSend(v8, "setString:", &stru_100735290);
LABEL_18:
            v11 = 0;
            v9 = 0;
            goto LABEL_10;
          }
          if ( (_DWORD)v12 != 39 )
          {
            objc_msgSend(v8, "appendFormat:", CFSTR("%C"), v12);
            goto LABEL_18;
          }
        }
        objc_msgSend(v8, "appendFormat:", CFSTR("%C"), v12);
        v11 = 0;
        v9 = v13;
      }
LABEL_10:
      ++v10;
    }
    while ( v10 < (unsigned __int64)objc_msgSend(v6, "length") );
  }
  v15 = objc_retainAutoreleasedReturnValue((id)sub_10010A4C8(v8));
  objc_msgSend(v7, "addObject:", v15);
  objc_release(v15);
  v16 = objc_msgSend(v7, "copy");
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
  if ( (unsigned __int64)objc_msgSend(v16, "count") >= 3 )
  {
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "firstObject"));
    v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "lowercaseString"));
    objc_release(v18);
    if ( ((unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("h2")) & 1) != 0 )
    {
      v20 = CFSTR("http2");
    }
    else if ( ((unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("hy")) & 1) != 0 )
    {
      v20 = CFSTR("hysteria");
    }
    else
    {
      if ( !(unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("hy2")) )
        goto LABEL_28;
      v20 = CFSTR("hysteria2");
    }
    objc_release(v19);
    v19 = (__CFString *)v20;
LABEL_28:
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "parseProxyOptions"));
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "objectForKeyedSubscript:", v19));
    objc_release(v17);
    if ( !v17 )
    {
LABEL_281:
      objc_release(v21);
      objc_release(v19);
      goto LABEL_282;
    }
    v182 = v21;
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "objectForKeyedSubscript:", v19));
    v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "objectForKeyedSubscript:", CFSTR("fields")));
    if ( !v23 )
    {
      v195[0] = CFSTR("host");
      v195[1] = CFSTR("port");
      v23 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v195, 2));
    }
    v181 = v22;
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "objectForKeyedSubscript:", CFSTR("type")));
    objc_release(v19);
    v26 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v25);
    v27 = -[NSArray count](v23, "count");
    v184 = v24;
    objc_msgSend(v26, "setObject:forKeyedSubscript:", v24, CFSTR("type"));
    if ( v183 )
      v28 = v183;
    else
      v28 = &stru_100735290;
    objc_msgSend(v26, "setObject:forKeyedSubscript:", v28, CFSTR("title"));
    if ( v27 )
    {
      v29 = 0;
      while ( 1 )
      {
        v30 = objc_retainAutoreleasedReturnValue(-[NSArray objectAtIndexedSubscript:](v23, "objectAtIndexedSubscript:", v29++));
        if ( (unsigned __int64)objc_msgSend(v16, "count") <= v29 )
          break;
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", v29));
        v32 = objc_retainAutoreleasedReturnValue((id)sub_10010A4C8(v31));
        objc_release(v31);
        if ( (unsigned int)objc_msgSend(v30, "isEqualToString:", CFSTR("port")) )
        {
          v33 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", objc_msgSend(v32, "intValue")));
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v33, v30);
          objc_release(v33);
        }
        else
        {
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v32, v30);
        }
        objc_release(v32);
        objc_release(v30);
        if ( v27 == (char *)v29 )
          goto LABEL_43;
      }
      objc_release(v30);
    }
LABEL_43:
    v186 = (unsigned __int8)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("VLESS"));
    v185 = v23;
    if ( v27 < objc_msgSend(v16, "count") )
    {
      v34 = 0;
      v35 = CFSTR("=");
      do
      {
        v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "objectAtIndexedSubscript:", v27));
        v37 = (char *)-[__CFString rangeOfString:](v36, "rangeOfString:", v35);
        if ( v37 != (char *)0x7FFFFFFFFFFFFFFFLL )
        {
          v39 = v37;
          v40 = v35;
          v41 = objc_retainAutoreleasedReturnValue(-[__CFString substringToIndex:](v36, "substringToIndex:", v37));
          v42 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_10010A4C8(v41));
          objc_release(v41);
          v43 = objc_retainAutoreleasedReturnValue(-[__CFString substringFromIndex:](v36, "substringFromIndex:", v39 + 1));
          v38 = (__CFString *)objc_retainAutoreleasedReturnValue((id)sub_10010A4C8(v43));
          objc_release(v36);
          objc_release(v43);
          if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("username")) )
          {
            if ( (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("SSH")) )
            {
              v44 = v26;
              v45 = v38;
              v46 = CFSTR("user");
              goto LABEL_62;
            }
LABEL_61:
            v44 = v26;
            v45 = v38;
            v46 = CFSTR("password");
LABEL_62:
            objc_msgSend(v44, "setObject:forKeyedSubscript:", v45, v46);
LABEL_63:
            v23 = v185;
LABEL_64:
            objc_release(v42);
            v35 = v40;
            goto LABEL_65;
          }
          if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("psk")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("password")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("token")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("auth")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("presharedKey")) & 1) != 0
            || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("key")) )
          {
            goto LABEL_61;
          }
          v23 = v185;
          if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("aead-method")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("encrypt-method")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("method")) & 1) != 0
            || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("encrypt")) )
          {
            v47 = v26;
            v48 = v38;
            v49 = CFSTR("method");
            goto LABEL_73;
          }
          if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("peer")) & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("sni")) & 1) != 0
            || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("server-name")) )
          {
            v47 = v26;
            v48 = v38;
            v49 = CFSTR("peer");
            goto LABEL_73;
          }
          if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("aead")) & 1) != 0
            || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("vmess-aead")) )
          {
            if ( (unsigned int)-[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("true")) )
              v48 = CFSTR("0");
            else
              v48 = &stru_100735290;
            v47 = v26;
            v49 = CFSTR("alterId");
            goto LABEL_73;
          }
          if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("skip-common-name-verify"))
              & 1) != 0
            || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("skip-cert-verify")) & 1) != 0
            || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("insecure")) )
          {
            v50 = objc_retainAutoreleasedReturnValue(
                    +[NSNumber numberWithBool:](
                      &OBJC_CLASS___NSNumber,
                      "numberWithBool:",
                      -[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("true"))));
            v51 = v26;
            v52 = v50;
            v53 = CFSTR("allowInsecure");
          }
          else
          {
            if ( (unsigned int)-[__CFString isEqualToString:](
                                 v42,
                                 "isEqualToString:",
                                 CFSTR("server-cert-fingerprint-sha256")) )
            {
              v44 = v26;
              v45 = v38;
              v46 = CFSTR("hpkp");
              goto LABEL_62;
            }
            if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("fingerprint")) )
            {
              v44 = v26;
              v45 = v38;
              v46 = CFSTR("tlsProfile");
              goto LABEL_62;
            }
            if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("obfs-param")) & 1) != 0
              || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("grpc-service-name")) )
            {
              v44 = v26;
              v45 = v38;
              v46 = CFSTR("obfsParam");
              goto LABEL_62;
            }
            if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("security")) )
            {
              if ( ((unsigned int)-[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("tls")) & 1) != 0 )
                v54 = 1;
              else
                v54 = (__int64)-[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("reality"));
              v50 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v54));
              v51 = v26;
              v52 = v50;
              v53 = CFSTR("tls");
            }
            else
            {
              if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("pbk")) )
              {
                v44 = v26;
                v45 = v38;
                v46 = CFSTR("publicKey");
                goto LABEL_62;
              }
              if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("sid")) )
              {
                v44 = v26;
                v45 = v38;
                v46 = CFSTR("shortId");
                goto LABEL_62;
              }
              if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("flow")) )
              {
                if ( !(unsigned int)-[__CFString hasPrefix:](v38, "hasPrefix:", CFSTR("xtls-rprx-vision")) )
                {
                  v23 = v185;
                  if ( (unsigned int)-[__CFString hasPrefix:](v38, "hasPrefix:", CFSTR("xtls-rprx")) )
                  {
                    v55 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 1));
                    objc_msgSend(v26, "setObject:forKeyedSubscript:", v55, CFSTR("xtls"));
                    objc_release(v55);
                  }
                  goto LABEL_64;
                }
                v50 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 2));
                v51 = v26;
                v52 = v50;
                v53 = CFSTR("xtls");
              }
              else
              {
                if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("procotol")) )
                {
                  v44 = v26;
                  v45 = v38;
                  v46 = CFSTR("proto");
                  goto LABEL_62;
                }
                if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("always-use-connect")) )
                {
                  v44 = v26;
                  v45 = CFSTR("connect");
                  v46 = CFSTR("method");
                  goto LABEL_62;
                }
                if ( ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("tfo")) & 1) != 0
                  || ((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("tls")) & 1) != 0
                  || (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("mux")) )
                {
                  v50 = objc_retainAutoreleasedReturnValue(
                          +[NSNumber numberWithBool:](
                            &OBJC_CLASS___NSNumber,
                            "numberWithBool:",
                            -[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("true"))));
                  v51 = v26;
                  v52 = v50;
                  v53 = v42;
                }
                else if ( (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("Sudoku"))
                       && (((unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("multiplex")) & 1) != 0
                        || (unsigned int)-[__CFString isEqualToString:](
                                           v42,
                                           "isEqualToString:",
                                           CFSTR("http-mask-multiplex"))) )
                {
                  if ( -[__CFString caseInsensitiveCompare:](v38, "caseInsensitiveCompare:", CFSTR("on")) )
                    v56 = -[__CFString caseInsensitiveCompare:](v38, "caseInsensitiveCompare:", CFSTR("true")) == 0;
                  else
                    v56 = 1;
                  v50 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v56));
                  -[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("http-mask-multiplex"));
                  v51 = v26;
                  v52 = v50;
                  v53 = CFSTR("mux");
                }
                else
                {
                  if ( !(unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("udp-relay")) )
                  {
                    if ( (unsigned int)-[__CFString isEqualToString:](v42, "isEqualToString:", CFSTR("type")) )
                    {
                      v44 = v26;
                      v45 = v38;
                      v46 = CFSTR("$type");
                      goto LABEL_62;
                    }
                    v57 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", v42));
                    objc_release(v57);
                    v23 = v185;
                    if ( v57 )
                      goto LABEL_64;
                    v47 = v26;
                    v48 = v38;
                    v49 = v42;
LABEL_73:
                    objc_msgSend(v47, "setObject:forKeyedSubscript:", v48, v49);
                    goto LABEL_64;
                  }
                  v50 = objc_retainAutoreleasedReturnValue(
                          +[NSNumber numberWithBool:](
                            &OBJC_CLASS___NSNumber,
                            "numberWithBool:",
                            -[__CFString isEqualToString:](v38, "isEqualToString:", CFSTR("true"))));
                  v51 = v26;
                  v52 = v50;
                  v53 = CFSTR("udp");
                }
              }
            }
          }
          objc_msgSend(v51, "setObject:forKeyedSubscript:", v52, v53);
          objc_release(v50);
          goto LABEL_63;
        }
        if ( (v186 & 1) != 0 )
        {
          if ( !v34 )
          {
            objc_msgSend(v26, "setObject:forKeyedSubscript:", v36, CFSTR("password"));
            v186 = 1;
            goto LABEL_51;
          }
          if ( v34 == 1 )
            objc_msgSend(v26, "setObject:forKeyedSubscript:", v36, CFSTR("obfs"));
        }
        v186 = 0;
LABEL_51:
        v38 = v36;
LABEL_65:
        objc_release(v38);
        ++v27;
        ++v34;
      }
      while ( v27 < objc_msgSend(v16, "count") );
    }
    v19 = v184;
    if ( ((unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("TUIC")) & 1) != 0 )
    {
      v58 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("version")));
      if ( v58 )
      {
        v59 = v58;
        v60 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("version")));
        if ( (unsigned int)objc_msgSend(v60, "intValue") == 5 )
        {
          v61 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("uuid")));
          objc_release(v61);
          objc_release(v60);
          objc_release(v59);
          if ( !v61 )
            goto LABEL_138;
          v59 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("uuid")));
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v59, CFSTR("user"));
        }
        else
        {
          objc_release(v60);
        }
        objc_release(v59);
      }
    }
LABEL_138:
    v62 = (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("Vmess"));
    v63 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("method")));
    v64 = v63;
    if ( v62 )
    {
      v65 = objc_msgSend(v63, "length");
      objc_release(v64);
      if ( v65 )
        goto LABEL_144;
      v66 = CFSTR("auto");
    }
    else
    {
      objc_release(v63);
      if ( v64 )
        goto LABEL_144;
      v66 = &stru_100735290;
    }
    objc_msgSend(v26, "setObject:forKeyedSubscript:", v66, CFSTR("method"));
LABEL_144:
    if ( (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("Juicity")) )
    {
      v67 = CFSTR("pinned_certchain_sha256");
      v68 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("pinned_certchain_sha256")));
      objc_release(v68);
      if ( v68
        || (v67 = CFSTR("pinned-certchain-sha256"),
            v69 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("pinned-certchain-sha256"))),
            objc_release(v69),
            v69)
        || (v67 = CFSTR("pinSHA256"),
            v70 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("pinSHA256"))),
            objc_release(v70),
            v70) )
      {
        v71 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", v67));
        objc_msgSend(v26, "setObject:forKeyedSubscript:", v71, CFSTR("hpkp"));
        objc_release(v71);
      }
      v72 = CFSTR("congestion-controller");
      v73 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("congestion-controller")));
      objc_release(v73);
      if ( v73
        || (v72 = CFSTR("congestion_controller"),
            v74 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("congestion_controller"))),
            objc_release(v74),
            v74) )
      {
        v75 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", v72));
        objc_msgSend(v26, "setObject:forKeyedSubscript:", v75, CFSTR("proto"));
        objc_release(v75);
      }
      v76 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("uuid")));
      objc_release(v76);
      if ( v76 )
      {
        v77 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("uuid")));
        objc_msgSend(v26, "setObject:forKeyedSubscript:", v77, CFSTR("user"));
        objc_release(v77);
      }
    }
    if ( (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("SSH")) )
    {
      v78 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("idle-timeout")));
      objc_msgSend(v26, "setObject:forKeyedSubscript:", v78, CFSTR("keepalive"));
      objc_release(v78);
    }
    if ( (unsigned int)-[__CFString isEqualToString:](v184, "isEqualToString:", CFSTR("Sudoku")) )
    {
      v194[0] = CFSTR("table-type");
      v194[1] = CFSTR("custom-table");
      v194[2] = CFSTR("custom-tables");
      v194[3] = CFSTR("padding-min");
      v194[4] = CFSTR("padding-max");
      v194[5] = CFSTR("enable-pure-downlink");
      v194[6] = CFSTR("http-mask");
      v194[7] = CFSTR("httpmask");
      v194[8] = CFSTR("http-mask-mode");
      v194[9] = CFSTR("http-mask-host");
      v194[10] = CFSTR("http-mask-tls");
      v194[11] = CFSTR("path-root");
      v79 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v194, 12));
      v80 = objc_retainAutoreleasedReturnValue(+[NSMutableDictionary dictionary](&OBJC_CLASS___NSMutableDictionary, "dictionary"));
      v187 = 0u;
      v188 = 0u;
      v189 = 0u;
      v190 = 0u;
      v81 = objc_retain(v79);
      v82 = -[NSArray countByEnumeratingWithState:objects:count:](
              v81,
              "countByEnumeratingWithState:objects:count:",
              &v187,
              v193,
              16);
      if ( v82 )
      {
        v83 = v82;
        v84 = *(_QWORD *)v188;
        do
        {
          for ( i = 0; i != v83; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v188 != v84 )
              objc_enumerationMutation(v81);
            v86 = *(_QWORD *)(*((_QWORD *)&v187 + 1) + 8LL * (_QWORD)i);
            v87 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", v86));
            objc_release(v87);
            if ( v87 )
            {
              v88 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", v86));
              objc_msgSend(v80, "setObject:forKeyedSubscript:", v88, v86);
              objc_release(v88);
            }
          }
          v83 = -[NSArray countByEnumeratingWithState:objects:count:](
                  v81,
                  "countByEnumeratingWithState:objects:count:",
                  &v187,
                  v193,
                  16);
        }
        while ( v83 );
      }
      objc_release(v81);
      if ( objc_msgSend(v80, "count")
        && (v89 = objc_retain(
                    objc_retainAutoreleasedReturnValue(
                      +[NSJSONSerialization dataWithJSONObject:options:error:](
                        &OBJC_CLASS___NSJSONSerialization,
                        "dataWithJSONObject:options:error:",
                        v80,
                        0,
                        0))),
            objc_release(v89),
            v89) )
      {
        v90 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithData:encoding:", v89, 4);
        objc_msgSend(v26, "setObject:forKeyedSubscript:", v90, CFSTR("obfsParam"));
        objc_release(v90);
        objc_release(v89);
      }
      else
      {
        objc_msgSend(v26, "setObject:forKeyedSubscript:", &stru_100735290, CFSTR("obfsParam"));
      }
      v91 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("http-mask")));
      v92 = v91;
      v93 = CFSTR("httpmask");
      v19 = v184;
      v23 = v185;
      if ( v91 && !(unsigned int)objc_msgSend(v91, "boolValue") )
        v93 = &stru_100735290;
      objc_msgSend(v26, "setObject:forKeyedSubscript:", v93, CFSTR("obfs"));
      objc_release(v92);
      objc_release(v80);
      objc_release(v81);
    }
    if ( !(unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("Mieru")) )
    {
LABEL_189:
      if ( (unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("Snell")) )
      {
        v104 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("version")));
        if ( v104 )
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v104, CFSTR("proto"));
        v105 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("reuse")));
        v106 = v105;
        if ( v105 )
        {
          v107 = objc_retainAutoreleasedReturnValue(
                   +[NSNumber numberWithBool:](
                     &OBJC_CLASS___NSNumber,
                     "numberWithBool:",
                     objc_msgSend(v105, "isEqualToString:", CFSTR("true"))));
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v107, CFSTR("mux"));
          objc_release(v107);
        }
        objc_release(v106);
        objc_release(v104);
      }
      if ( (unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("Hysteria2")) )
      {
        v108 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("upmbps")));
        objc_release(v108);
        if ( !v108 )
        {
          v109 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("upload-bandwidth")));
          v110 = (__CFString *)v109;
          if ( v109 )
            v111 = v109;
          else
            v111 = &stru_100735290;
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v111, CFSTR("upmbps"));
          objc_release(v110);
        }
        v112 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("downmbps")));
        objc_release(v112);
        if ( !v112 )
        {
          v113 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("download-bandwidth")));
          v114 = (__CFString *)v113;
          if ( v113 )
            v115 = v113;
          else
            v115 = &stru_100735290;
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v115, CFSTR("downmbps"));
          objc_release(v114);
        }
        v116 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("port-hopping")));
        objc_release(v116);
        if ( v116 )
        {
          v117 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("port-hopping")));
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v117, CFSTR("mport"));
          objc_release(v117);
        }
        v118 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs")));
        objc_release(v118);
        v119 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfsParam")));
        v120 = v119;
        if ( v118 )
        {
          objc_release(v119);
          if ( v120 )
            goto LABEL_243;
          v121 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs-password")));
          v122 = v121;
          if ( v121 )
            v123 = v121;
          else
            v123 = &stru_100735290;
          v124 = CFSTR("obfsParam");
          goto LABEL_241;
        }
        objc_release(v119);
        if ( v120 )
          objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("salamander"), CFSTR("obfs"));
      }
      else
      {
        v125 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs")));
        objc_release(v125);
        if ( v125 )
        {
          v126 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfsParam")));
          if ( v126 )
          {
            objc_msgSend(v26, "setObject:forKeyedSubscript:", v126, CFSTR("obfsParam"));
          }
          else
          {
            v143 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs-host")));
            v144 = (__CFString *)v143;
            if ( v143 )
              v145 = v143;
            else
              v145 = &stru_100735290;
            objc_msgSend(v26, "setObject:forKeyedSubscript:", v145, CFSTR("obfsParam"));
            objc_release(v144);
          }
          objc_release(v126);
          v146 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs-uri")));
          v122 = v146;
          if ( v146 )
            v123 = v146;
          else
            v123 = &stru_100735290;
          v124 = CFSTR("path");
LABEL_241:
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v123, v124);
          v142 = (__CFString *)v122;
LABEL_242:
          objc_release(v142);
          goto LABEL_243;
        }
        v127 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("ws")));
        if ( v127 )
        {
          v128 = v127;
          v129 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("ws")));
          v130 = (unsigned int)objc_msgSend(v129, "isEqualToString:", CFSTR("true"));
          objc_release(v129);
          objc_release(v128);
          if ( v130 )
          {
            objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("websocket"), CFSTR("obfs"));
            v131 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("ws-path")));
            v132 = (__CFString *)v131;
            v133 = v131 ? (__CFString *)v131 : CFSTR("/");
            objc_msgSend(v26, "setObject:forKeyedSubscript:", v133, CFSTR("path"));
            objc_release(v132);
            objc_msgSend(v26, "setObject:forKeyedSubscript:", &stru_100735290, CFSTR("obfsParam"));
            v134 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("ws-headers")));
            objc_release(v134);
            if ( v134 )
            {
              v135 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("ws-headers")));
              v136 = (__CFString *)objc_retainAutoreleasedReturnValue((id)((__int64 (*)(void))sub_10010A5BC)());
              objc_release(v135);
              if ( -[__CFString count](v136, "count") )
              {
                v137 = objc_retainAutoreleasedReturnValue(
                         +[NSJSONSerialization dataWithJSONObject:options:error:](
                           &OBJC_CLASS___NSJSONSerialization,
                           "dataWithJSONObject:options:error:",
                           v136,
                           0,
                           0));
                if ( v137 )
                {
                  v138 = (const __CFString *)objc_msgSend(
                                               objc_alloc((Class)&OBJC_CLASS___NSString),
                                               "initWithData:encoding:",
                                               v137,
                                               4);
                  v139 = v138;
                  if ( v138 )
                    v140 = v138;
                  else
                    v140 = &stru_100735290;
                  objc_msgSend(v26, "setObject:forKeyedSubscript:", v140, CFSTR("obfsParam"));
                  v141 = (__CFString *)v139;
                  v23 = v185;
                  objc_release(v141);
                }
                objc_release(v137);
              }
              v142 = v136;
              goto LABEL_242;
            }
          }
        }
      }
LABEL_243:
      if ( (unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("WireGuard")) )
      {
        v147 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs")));
        if ( (unsigned int)objc_msgSend(v147, "isEqualToString:", CFSTR("amneziawg")) )
        {
          v148 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfsParam")));
          if ( objc_msgSend(v148, "length")
            && ((unsigned int)objc_msgSend(v148, "hasPrefix:", CFSTR("{")) & 1) == 0
            && ((unsigned int)objc_msgSend(v148, "hasSuffix:", CFSTR("}")) & 1) == 0 )
          {
            v149 = objc_retainAutoreleasedReturnValue((id)sub_10010A5BC(v148));
            if ( objc_msgSend(v149, "count") )
            {
              v150 = objc_retainAutoreleasedReturnValue(
                       +[NSJSONSerialization dataWithJSONObject:options:error:](
                         &OBJC_CLASS___NSJSONSerialization,
                         "dataWithJSONObject:options:error:",
                         v149,
                         0,
                         0));
              v151 = (const __CFString *)objc_msgSend(
                                           objc_alloc((Class)&OBJC_CLASS___NSString),
                                           "initWithData:encoding:",
                                           v150,
                                           4);
              v152 = (__CFString *)v151;
              if ( v151 )
                v153 = v151;
              else
                v153 = &stru_100735290;
              objc_msgSend(v26, "setObject:forKeyedSubscript:", v153, CFSTR("obfsParam"));
              objc_release(v152);
              v154 = v150;
              v23 = v185;
              objc_release(v154);
            }
            objc_release(v149);
          }
          objc_release(v148);
        }
        objc_release(v147);
      }
      if ( (unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("HTTP"))
        && (v155 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("tls"))),
            v156 = (unsigned int)objc_msgSend(v155, "boolValue"),
            objc_release(v155),
            v156) )
      {
        v157 = off_10071C5E0;
      }
      else
      {
        if ( !(unsigned int)-[__CFString isEqualToString:](v19, "isEqualToString:", CFSTR("Socks5"))
          || (v158 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("tls"))),
              v159 = (unsigned int)objc_msgSend(v158, "boolValue"),
              objc_release(v158),
              !v159) )
        {
          v160 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("$type")));
          v161 = v160;
          if ( v160 )
          {
            v162 = objc_retain(v160);
          }
          else
          {
            v163 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfs")));
            v164 = v163;
            if ( !v163 )
              v163 = &stru_100735290;
            v162 = objc_retain(v163);
            objc_release(v164);
          }
          objc_release(v161);
          if ( (unsigned int)-[__CFString isEqualToString:](v162, "isEqualToString:", CFSTR("xhttp")) )
          {
            objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("xhttp"), CFSTR("obfs"));
            v165 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("extra")));
            v166 = objc_opt_class(&OBJC_CLASS___NSString);
            if ( (objc_opt_isKindOfClass(v165, v166) & 1) != 0 )
            {
              v167 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfsParam")));
              v168 = objc_retainAutoreleasedReturnValue((id)sub_10017912C((int)v165, v167));
              objc_msgSend(v26, "setObject:forKeyedSubscript:", v168, CFSTR("obfsParam"));
              objc_release(v168);
              v169 = v167;
              v23 = v185;
              objc_release(v169);
            }
            objc_release(v165);
          }
          objc_release(v162);
          goto LABEL_273;
        }
        v157 = off_10071C5D0;
      }
      objc_msgSend(v26, "setObject:forKeyedSubscript:", *v157, CFSTR("type"));
      objc_msgSend(v26, "removeObjectForKey:", CFSTR("tls"));
LABEL_273:
      v170 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("shadow-tls-password")));
      objc_release(v170);
      if ( v170 )
      {
        objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("shadow-tls"), CFSTR("plugin"));
        v191[0] = CFSTR("version");
        v171 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("shadow-tls-version")));
        v172 = (__CFString *)v171;
        v173 = CFSTR("2");
        if ( v171 )
          v173 = v171;
        v192[0] = v173;
        v191[1] = CFSTR("host");
        v174 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("shadow-tls-sni")));
        v175 = (__CFString *)v174;
        if ( v174 )
          v176 = v174;
        else
          v176 = &stru_100735290;
        v192[1] = v176;
        v191[2] = CFSTR("password");
        v177 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("shadow-tls-password")));
        v192[2] = v177;
        v178 = objc_retainAutoreleasedReturnValue(
                 +[NSDictionary dictionaryWithObjects:forKeys:count:](
                   &OBJC_CLASS___NSDictionary,
                   "dictionaryWithObjects:forKeys:count:",
                   v192,
                   v191,
                   3));
        objc_msgSend(v26, "setObject:forKeyedSubscript:", v178, CFSTR("pluginParam"));
        v179 = v178;
        v23 = v185;
        objc_release(v179);
        objc_release(v177);
        objc_release(v175);
        objc_release(v172);
      }
      v17 = objc_msgSend(v26, "copy");
      objc_release(v26);
      objc_release(v23);
      objc_release(v181);
      v21 = v182;
      goto LABEL_281;
    }
    v94 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("transport")));
    v95 = v94;
    if ( v94 && (unsigned int)objc_msgSend(v94, "isEqualToString:", CFSTR("udp")) )
      objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("udp"), CFSTR("proto"));
    v96 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("traffic-pattern")));
    objc_release(v95);
    if ( v96 )
    {
      objc_msgSend(v26, "setObject:forKeyedSubscript:", CFSTR("traffic-pattern"), CFSTR("obfs"));
      v97 = CFSTR("obfsParam");
      v98 = v26;
      v99 = v96;
    }
    else
    {
      v100 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("obfsParam")));
      objc_release(v100);
      if ( !v100 )
      {
LABEL_183:
        v101 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "objectForKeyedSubscript:", CFSTR("user-hint-is-mandatory")));
        objc_release(v96);
        if ( v101 )
        {
          if ( ((unsigned int)objc_msgSend(v101, "isEqualToString:", CFSTR("1")) & 1) != 0 )
            v102 = 1;
          else
            v102 = (__int64)objc_msgSend(v101, "isEqualToString:", CFSTR("true"));
          v103 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v102));
          objc_msgSend(v26, "setObject:forKeyedSubscript:", v103, CFSTR("ota"));
          objc_release(v103);
        }
        objc_release(v101);
        goto LABEL_189;
      }
      v99 = CFSTR("traffic-pattern");
      v97 = CFSTR("obfs");
      v98 = v26;
    }
    objc_msgSend(v98, "setObject:forKeyedSubscript:", v99, v97);
    goto LABEL_183;
  }
  v17 = 0;
LABEL_282:
  objc_release(v16);
  objc_release(v6);
  objc_release(v183);
  return objc_autoreleaseReturnValue(v17);
}
