// -[DLWRuleManager ruleOfHost:resolved:] @ 0x10008fe2c
id __cdecl -[DLWRuleManager ruleOfHost:resolved:](DLWRuleManager *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  NSString *p_isa; // x19
  unsigned __int64 v7; // x24
  char v8; // w9
  __int64 v9; // x21
  id v10; // x20
  __int64 v11; // x2
  __int64 v12; // x8
  __int64 v13; // x21
  unsigned __int64 v14; // x23
  int v15; // w0
  char v16; // w8
  unsigned __int64 v17; // x26
  unsigned __int64 v18; // x27
  unsigned int v19; // w28
  MMDB *v20; // x0
  MMDB *v21; // x25
  NSDictionary *v22; // x26
  unsigned int v23; // w27
  MMDB *v24; // x25
  void *v25; // x26
  NSDictionary *v26; // x27
  NSNumber *v27; // x28
  unsigned __int64 v28; // x0
  char v29; // w9
  unsigned __int64 v30; // x28
  unsigned int v31; // w27
  unsigned __int64 v32; // x22
  NSString *v33; // x24
  __int16 v34; // w8
  MMDB *v35; // x0
  MMDB *v36; // x24
  NSDictionary *v37; // x25
  unsigned __int64 v38; // x22
  unsigned int v39; // w26
  MMDB *v40; // x25
  NSDictionary *v41; // x22
  unsigned __int64 v42; // x0
  char v43; // w9
  int v44; // w8
  unsigned __int64 v45; // x22
  MMDB *v46; // x21
  unsigned __int64 v47; // x0
  unsigned __int8 v48; // w8
  unsigned __int64 v49; // x8
  unsigned __int64 v50; // x21
  unsigned int v52; // w22
  unsigned __int64 v53; // x27
  unsigned int v54; // [xsp+14h] [xbp-9Ch]
  int v55; // [xsp+24h] [xbp-8Ch]
  __int64 v56; // [xsp+28h] [xbp-88h]
  unsigned int v57; // [xsp+30h] [xbp-80h]
  unsigned __int8 v58; // [xsp+3Fh] [xbp-71h] BYREF
  unsigned __int64 v59; // [xsp+40h] [xbp-70h] BYREF
  _BYTE v60[16]; // [xsp+48h] [xbp-68h] BYREF

  v4 = a4;
  p_isa = (NSString *)objc_retain(a3);
  v7 = -[DLWRuleManager finalValue](self, "finalValue");
  v59 = 0;
  v58 = 0;
  if ( !-[NSString length](p_isa, "length") )
  {
    if ( (v7 & 0x10) != 0 )
      v13 = (v7 >> 8) & 0x3F | 0x80;
    else
      v13 = (v7 >> 8) & 0xF | 0x20;
    v10 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
    objc_msgSend(v10, "setValue:", v7 & 0xFFFFFFFFFFFF00FFLL | (v13 << 8));
    goto LABEL_64;
  }
  if ( v4 )
  {
    v8 = 6;
    if ( (v7 & 0x10) == 0 )
      v8 = 4;
    if ( BYTE1(v7) >> v8 == 2 )
    {
      if ( (v7 & 0x10) != 0 )
        v9 = (v7 >> 8) & 0x3F | 0x80;
      else
        v9 = (v7 >> 8) & 0xF | 0x20;
      v10 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
      objc_msgSend(v10, "setValue:", v7 & 0xFFFFFFFFFFFF00FFLL | (v9 << 8));
      objc_msgSend(v10, "setQuery:", p_isa);
      goto LABEL_64;
    }
  }
  if ( inet_pton(2, -[NSString UTF8String](objc_retainAutorelease(p_isa), "UTF8String"), v60) == 1 )
  {
    v11 = 32;
    v56 = 4;
    v12 = 8;
  }
  else
  {
    if ( inet_pton(30, -[NSString UTF8String](objc_retainAutorelease(p_isa), "UTF8String"), v60) != 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDomain:](self, "ruleOfDomain:", p_isa));
      goto LABEL_64;
    }
    v11 = 128;
    v56 = 16;
    v12 = 32;
  }
  v14 = v7 >> 8;
  v15 = sub_10014E07C((char *)self + v12, v60, v11, &v58, &v59);
  if ( !v15 )
    goto LABEL_23;
  v16 = 6;
  if ( (v59 & 0x10) == 0 )
    v16 = 4;
  if ( BYTE1(v59) >> v16 == 2 && v4 )
  {
LABEL_23:
    v55 = 0;
    v57 = -1;
  }
  else
  {
    v55 = v15;
    v7 = v59;
    v14 = v59 >> 8;
    v57 = WORD1(v59);
  }
  v17 = HIDWORD(v7);
  v18 = v7 >> 16;
  v19 = (unsigned __int8)v7;
  v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asnMmdb](self, "asnMmdb"));
  if ( v20 )
  {
    v21 = v20;
    v22 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asns](self, "asns"));
    if ( -[NSDictionary count](v22, "count") )
    {
      v23 = -[DLWRuleManager minAsnValue](self, "minAsnValue");
      objc_release(v22);
      objc_release(v21);
      if ( v23 >= v57
        || (v24 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asnMmdb](self, "asnMmdb")),
            v25 = (void *)-[MMDB lookupAsnWithBytes:length:](v24, "lookupAsnWithBytes:length:", v60, v56),
            objc_release(v24),
            !(_DWORD)v25) )
      {
        LOWORD(v18) = WORD1(v7);
        v17 = HIDWORD(v7);
        goto LABEL_43;
      }
      v26 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asns](self, "asns"));
      v27 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", v25));
      v21 = (MMDB *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v26, "objectForKeyedSubscript:", v27));
      objc_release(v27);
      objc_release(v26);
      if ( v21 )
      {
        v28 = (unsigned __int64)-[MMDB longLongValue](v21, "longLongValue");
        v29 = 6;
        if ( (v28 & 0x10) == 0 )
          v29 = 4;
        if ( BYTE1(v28) >> v29 != 2 || !v4 )
        {
          v30 = v28 >> 16;
          if ( !v55 )
          {
            v52 = (unsigned __int8)v28;
            v53 = HIDWORD(v28);
            LOBYTE(v14) = BYTE1(v28);
            v33 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v25));
            objc_release(p_isa);
            v57 = (unsigned __int16)v30;
            v55 = 1;
            v34 = v30;
            v19 = v52;
            v17 = v53;
            goto LABEL_66;
          }
          v31 = WORD1(v28);
          if ( WORD1(v28) < WORD1(v7) )
          {
            v54 = (unsigned __int8)v28;
            v32 = HIDWORD(v28);
            LOBYTE(v14) = BYTE1(v28);
            v33 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%d"), v25));
            objc_release(p_isa);
            v55 = 1;
            v34 = v30;
            v19 = v54;
            v17 = v32;
            v57 = v31;
LABEL_66:
            LOWORD(v18) = v34;
            p_isa = v33;
            goto LABEL_42;
          }
        }
      }
      v19 = (unsigned __int8)v7;
      LOWORD(v18) = WORD1(v7);
    }
    else
    {
      objc_release(v22);
    }
    v17 = HIDWORD(v7);
LABEL_42:
    objc_release(v21);
  }
LABEL_43:
  v35 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
  if ( v35 )
  {
    v36 = v35;
    v37 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager geoips](self, "geoips"));
    if ( -[NSDictionary count](v37, "count") )
    {
      v38 = v17;
      v39 = -[DLWRuleManager minGeoipValue](self, "minGeoipValue");
      objc_release(v37);
      objc_release(v36);
      if ( v39 >= v57 )
      {
        v17 = v38;
        goto LABEL_58;
      }
      v40 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
      v36 = (MMDB *)objc_retainAutoreleasedReturnValue(-[MMDB lookupWithBytes:length:](v40, "lookupWithBytes:length:", v60, v56));
      objc_release(v40);
      v17 = v38;
      if ( !-[MMDB length](v36, "length") )
        goto LABEL_56;
      v41 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager geoips](self, "geoips"));
      v37 = (NSDictionary *)objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v41, "objectForKeyedSubscript:", v36));
      objc_release(v41);
      if ( v37 )
      {
        v42 = (unsigned __int64)-[NSDictionary longLongValue](v37, "longLongValue");
        v43 = 6;
        if ( (v42 & 0x10) == 0 )
          v43 = 4;
        v44 = !v4;
        if ( BYTE1(v42) >> v43 != 2 )
          v44 = 1;
        if ( !v55 && v44 )
        {
          v14 = v42 >> 8;
          v19 = (unsigned __int8)v42;
          v45 = v42 >> 16;
          v17 = HIDWORD(v42);
          v46 = objc_retain(v36);
          objc_release(p_isa);
          LOWORD(v18) = v45;
          p_isa = (NSString *)&v46->super.isa;
        }
      }
    }
    objc_release(v37);
LABEL_56:
    objc_release(v36);
  }
LABEL_58:
  v47 = -[DLWRuleManager finalValue](self, "finalValue");
  v48 = v14 | 0x80;
  if ( (v19 & 0x10) == 0 )
    v48 = v14 & 0xF | 0x20;
  v49 = ((unsigned __int64)(unsigned __int16)v18 << 16) | (v17 << 32) | ((unsigned __int64)(v48 & 0xBF) << 8) | v19;
  if ( (((unsigned __int64)(unsigned __int16)v18 << 16)
      | (v17 << 32)
      | ((unsigned __int64)(unsigned __int8)v14 << 8)
      | v19) == v47 )
    v50 = v49;
  else
    v50 = ((unsigned __int64)(unsigned __int16)v18 << 16)
        | (v17 << 32)
        | ((unsigned __int64)(unsigned __int8)v14 << 8)
        | v19;
  v10 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
  objc_msgSend(v10, "setValue:", v50);
  objc_msgSend(v10, "setQuery:", p_isa);
  objc_msgSend(v10, "setCidr:", v58);
LABEL_64:
  objc_release(p_isa);
  return objc_autoreleaseReturnValue(v10);
}
