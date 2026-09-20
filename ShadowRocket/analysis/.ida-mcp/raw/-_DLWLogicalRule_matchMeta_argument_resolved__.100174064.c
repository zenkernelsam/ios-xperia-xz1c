// -[DLWLogicalRule matchMeta:argument:resolved:] @ 0x100174064
bool __cdecl -[DLWLogicalRule matchMeta:argument:resolved:](DLWLogicalRule *self, SEL a2, id a3, id a4, bool *a5)
{
  id v8; // x19
  id v9; // x20
  DLWLogicalRule *v10; // x0
  void *v11; // x0
  void *v12; // x23
  void *v13; // x24
  void *v14; // x25
  void *v15; // x22
  void *v16; // x21
  void *v17; // x22
  NSIndexSet *v18; // x21
  unsigned __int8 v19; // w0
  DLWLogicalRule *v20; // x0
  void *v21; // x0
  void *v22; // x23
  void *v23; // x24
  void *v24; // x25
  NSIndexSet *v25; // x0
  DLWLogicalRule *v26; // x0
  DLWLogicalRule *v27; // x0
  DLWLogicalRule *v28; // x22
  void *v29; // x23
  NSRegularExpression *v30; // x21
  void *v31; // x24
  void *v32; // x25
  NSTextCheckingResult *v33; // x26
  void *v34; // x0
  void *v35; // x23
  void *v36; // x24
  void *v37; // x25
  __int64 (__fastcall **v38)(id, DLWRuleManager *); // x22
  DLWRuleManager *v39; // x23
  NSIndexSet *v40; // x24
  void *v41; // x0
  void *v42; // x22
  DLWLogicalRule *v43; // x0
  void *v44; // x0
  void *v45; // x23
  void *v46; // x24
  void *v47; // x25
  DLWRuleManager *v48; // x23
  unsigned int v49; // w24
  bool v50; // w0
  void *v51; // x22
  void *v52; // x23
  void *v53; // x24
  unsigned __int8 v54; // w23
  DLWLogicalRule *v55; // x0
  unsigned __int8 v56; // w22
  DLWLogicalRule *v57; // x0
  void *v59; // x25
  NSString *v60; // x21
  NSIndexSet *v61; // x0
  void *v62; // x25
  NSIndexSet *v63; // x21

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  switch ( -[DLWLogicalRule operator](self, "operator") )
  {
    case 0:
    case 3:
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "domain"));
      if ( v10 )
      {
        self = v10;
      }
      else
      {
        self = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
        if ( !self )
          goto LABEL_62;
      }
      if ( objc_msgSend(v9, "caseInsensitiveCompare:", self) )
        goto LABEL_62;
      goto LABEL_56;
    case 1:
    case 4:
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "domain"));
      if ( v20 )
      {
        self = v20;
      }
      else
      {
        self = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
        if ( !self )
          goto LABEL_62;
      }
      if ( ((unsigned int)-[DLWLogicalRule containsString:](self, "containsString:", v9) & 1) == 0 )
        goto LABEL_62;
      goto LABEL_56;
    case 2:
    case 5:
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "domain"));
      if ( v26 )
      {
        self = v26;
      }
      else
      {
        self = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
        if ( !self )
          goto LABEL_62;
      }
      if ( ((unsigned int)-[DLWLogicalRule hasSuffix:](self, "hasSuffix:", v9) & 1) == 0 )
        goto LABEL_62;
LABEL_56:
      objc_release(self);
      goto LABEL_57;
    case 6:
    case 7:
      v18 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule indexSet](self, "indexSet"));
      v19 = -[NSIndexSet containsIndex:](v18, "containsIndex:", (unsigned int)objc_msgSend(v8, "port"));
      goto LABEL_42;
    case 8:
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "srcIP"));
      goto LABEL_41;
    case 9:
    case 0xA:
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      if ( !v21 )
        goto LABEL_36;
      v22 = v21;
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      v24 = objc_msgSend(v23, "length");
      objc_release(v23);
      objc_release(v22);
      if ( !v24 )
        goto LABEL_36;
      v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
LABEL_41:
      v18 = v25;
      v19 = (unsigned __int8)-[NSIndexSet isEqualToString:](v25, "isEqualToString:", v9);
      goto LABEL_42;
    case 0xB:
    case 0x13:
      self = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "protocol"));
      objc_release(self);
      if ( !self )
        goto LABEL_65;
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "protocol"));
      v17 = objc_msgSend(v16, "caseInsensitiveCompare:", v9);
      objc_release(v16);
      if ( !v17 )
        goto LABEL_57;
      if ( objc_msgSend(v9, "caseInsensitiveCompare:", CFSTR("QUIC")) )
      {
        if ( !objc_msgSend(v9, "caseInsensitiveCompare:", CFSTR("TCP")) )
        {
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "protocol"));
          v19 = (unsigned __int8)-[NSIndexSet hasPrefix:](v18, "hasPrefix:", CFSTR("HTTP"));
LABEL_42:
          v56 = v19;
          objc_release(v18);
          if ( (v56 & 1) != 0 )
            goto LABEL_57;
        }
      }
      else if ( ((unsigned int)objc_msgSend(v8, "quicMatched") & 1) != 0 )
      {
        goto LABEL_57;
      }
      goto LABEL_64;
    case 0xC:
      v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      if ( !v34 )
        goto LABEL_36;
      v35 = v34;
      v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      v37 = objc_msgSend(v36, "length");
      objc_release(v36);
      objc_release(v35);
      if ( !v37 )
        goto LABEL_36;
      v38 = (__int64 (__fastcall **)(id, DLWRuleManager *))objc_retainAutoreleasedReturnValue(-[DLWLogicalRule geoCodeLookup](self, "geoCodeLookup"));
      if ( v38 )
      {
        v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
        v40 = (NSIndexSet *)objc_retainAutoreleasedReturnValue((id)v38[2](v38, v39));
      }
      else
      {
        v39 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v59 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
        v40 = (NSIndexSet *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupGeoCode:](v39, "lookupGeoCode:", v59));
        objc_release(v59);
      }
      objc_release(v39);
      v60 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule argument](self, "argument"));
      v54 = (unsigned __int8)-[NSIndexSet isEqualToString:](v40, "isEqualToString:", v60);
      objc_release(v60);
      v61 = v40;
      goto LABEL_70;
    case 0xD:
      v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      if ( !v44 )
        goto LABEL_36;
      v45 = v44;
      v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      v47 = objc_msgSend(v46, "length");
      objc_release(v46);
      objc_release(v45);
      if ( !v47 )
        goto LABEL_36;
      v38 = (__int64 (__fastcall **)(id, DLWRuleManager *))objc_retainAutoreleasedReturnValue(-[DLWLogicalRule asnLookup](self, "asnLookup"));
      if ( v38 )
      {
        v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
        v49 = v38[2](v38, v48);
      }
      else
      {
        v48 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v62 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
        v49 = -[DLWRuleManager lookupAsn:](v48, "lookupAsn:", v62);
        objc_release(v62);
      }
      objc_release(v48);
      v63 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule indexSet](self, "indexSet"));
      v54 = -[NSIndexSet containsIndex:](v63, "containsIndex:", v49);
      v61 = v63;
LABEL_70:
      objc_release(v61);
      v55 = (DLWLogicalRule *)v38;
      goto LABEL_71;
    case 0xE:
    case 0xF:
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      if ( !v11
        || (v12 = v11,
            v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP")),
            v14 = objc_msgSend(v13, "length"),
            objc_release(v13),
            objc_release(v12),
            !v14) )
      {
LABEL_36:
        v50 = -[DLWLogicalRule resolved](self, "resolved");
        LOBYTE(self) = 0;
        *a5 = v50;
        goto LABEL_65;
      }
      self = (DLWLogicalRule *)self->rfc5280;
      if ( !self )
        goto LABEL_65;
      v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "destIP"));
      LODWORD(self) = sub_100172030((int)self, (char *)objc_msgSend(objc_retainAutorelease(v15), "UTF8String"));
      objc_release(v15);
      if ( !(_DWORD)self )
        goto LABEL_65;
      goto LABEL_57;
    case 0x11:
      self = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "userAgent"));
      if ( !self )
        goto LABEL_65;
      v51 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "userAgent"));
      if ( !objc_msgSend(v51, "length") )
      {
        objc_release(v51);
LABEL_62:
        v57 = self;
        goto LABEL_63;
      }
      v52 = objc_msgSend(objc_retainAutorelease(v9), "UTF8String");
      v53 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "userAgent"));
      v54 = sub_100090B50(v52, objc_msgSend(objc_retainAutorelease(v53), "UTF8String"));
      objc_release(v53);
      objc_release(v51);
      v55 = self;
LABEL_71:
      objc_release(v55);
      if ( (v54 & 1) != 0 )
        goto LABEL_57;
      goto LABEL_64;
    case 0x12:
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "url"));
      if ( !v27 )
        goto LABEL_64;
      v28 = v27;
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "url"));
      if ( objc_msgSend(v29, "length") )
      {
        v30 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule regex](self, "regex"));
        v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "url"));
        v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "url"));
        v33 = objc_retainAutoreleasedReturnValue(
                -[NSRegularExpression firstMatchInString:options:range:](
                  v30,
                  "firstMatchInString:options:range:",
                  v31,
                  0,
                  0,
                  objc_msgSend(v32, "length")));
        objc_release(v33);
        objc_release(v32);
        objc_release(v31);
        objc_release(v30);
        objc_release(v29);
        objc_release(v28);
        if ( v33 )
        {
LABEL_57:
          LOBYTE(self) = 1;
          goto LABEL_65;
        }
      }
      else
      {
        objc_release(v29);
        v57 = v28;
LABEL_63:
        objc_release(v57);
      }
LABEL_64:
      LOBYTE(self) = 0;
LABEL_65:
      objc_release(v9);
      objc_release(v8);
      return (char)self;
    case 0x19:
      v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "domain"));
      v42 = v41;
      if ( v41 )
        v43 = objc_retain(v41);
      else
        v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "host"));
      self = v43;
      objc_release(v42);
      if ( -[DLWLogicalRule length](self, "length")
        && (sub_100090B50(
              objc_msgSend(objc_retainAutorelease(v9), "UTF8String"),
              -[DLWLogicalRule UTF8String](objc_retainAutorelease(self), "UTF8String"))
          & 1) != 0 )
      {
        goto LABEL_56;
      }
      goto LABEL_62;
    default:
      goto LABEL_57;
  }
}
