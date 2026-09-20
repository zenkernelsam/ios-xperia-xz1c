// -[DLWRuleManager ruleOfUrl:routingResult:] @ 0x10009132c
id __cdecl -[DLWRuleManager ruleOfUrl:routingResult:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x20
  NSArray *v8; // x21
  id v9; // x22
  unsigned int v11; // w22
  void *v12; // x0
  void *v13; // x22
  __int64 v14; // x26
  __int64 v15; // x27
  void *v16; // x25
  void *v17; // x0
  void *v18; // x23
  char v19; // w8
  void *v20; // x26
  void *v21; // x27
  unsigned int v22; // w28
  __int64 v23; // x25
  unsigned __int8 v24; // w28
  unsigned __int64 v25; // x27
  void *v26; // x26
  unsigned int v27; // w27
  void *v28; // x27
  id v29; // x24
  id v30; // x26
  void *v31; // x25
  unsigned int v32; // w27
  char v33; // [xsp+8h] [xbp-138h]
  id v34; // [xsp+10h] [xbp-130h] BYREF
  char v35; // [xsp+1Fh] [xbp-121h] BYREF
  __int128 v36; // [xsp+20h] [xbp-120h] BYREF
  __int128 v37; // [xsp+30h] [xbp-110h]
  __int128 v38; // [xsp+40h] [xbp-100h]
  __int128 v39; // [xsp+50h] [xbp-F0h]
  _BYTE v40[128]; // [xsp+60h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( -[DLWRuleManager rewriteEnable](self, "rewriteEnable") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager urlRewrites](self, "urlRewrites"));
    if ( !-[NSArray count](v8, "count") || (unsigned __int64)objc_msgSend(v6, "length") <= 7 )
      goto LABEL_4;
    v11 = (unsigned int)objc_msgSend(v6, "characterAtIndex:", 6);
    objc_release(v8);
    if ( v11 == 47 )
    {
      v38 = 0u;
      v39 = 0u;
      v36 = 0u;
      v37 = 0u;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager urlRewrites](self, "urlRewrites"));
      v12 = -[NSArray countByEnumeratingWithState:objects:count:](
              v8,
              "countByEnumeratingWithState:objects:count:",
              &v36,
              v40,
              16);
      if ( !v12 )
        goto LABEL_4;
      v13 = v12;
      v14 = *(_QWORD *)v37;
LABEL_10:
      v15 = 0;
      while ( 1 )
      {
        if ( *(_QWORD *)v37 != v14 )
          objc_enumerationMutation(v8);
        v16 = *(void **)(*((_QWORD *)&v36 + 1) + 8 * v15);
        v35 = 0;
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "replaceMatchesWithString:macthed:", v6, &v35));
        v18 = v17;
        if ( v35 == 1 )
          break;
        objc_release(v17);
        if ( v13 == (void *)++v15 )
        {
          v13 = -[NSArray countByEnumeratingWithState:objects:count:](
                  v8,
                  "countByEnumeratingWithState:objects:count:",
                  &v36,
                  v40,
                  16);
          if ( v13 )
            goto LABEL_10;
LABEL_4:
          objc_release(v8);
          goto LABEL_5;
        }
      }
      v9 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
      objc_msgSend(v9, "setUrl:", v18);
      objc_msgSend(v9, "setRegex:", v16);
      if ( (unsigned int)objc_msgSend(v16, "isUrlRegex") )
        v19 = 10;
      else
        v19 = 11;
      v33 = v19;
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
      if ( (unsigned int)objc_msgSend(v20, "isEqualToString:", CFSTR("302")) )
      {
        objc_release(v20);
      }
      else
      {
        v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
        v22 = (unsigned int)objc_msgSend(v21, "isEqualToString:", CFSTR("307"));
        objc_release(v21);
        objc_release(v20);
        if ( !v22 )
        {
          v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
          v27 = (unsigned int)objc_msgSend(v26, "isEqualToString:", CFSTR("HEADER"));
          objc_release(v26);
          if ( v27 )
          {
            objc_msgSend(v9, "setResult:", v7);
            v23 = 0;
            v25 = 0x2000;
            v24 = v33;
          }
          else
          {
            v28 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
            v34 = 0;
            v29 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupMatchedPolicy:group:](self, "lookupMatchedPolicy:group:", v28, &v34));
            v30 = objc_retain(v34);
            objc_release(v28);
            objc_msgSend(v9, "setGroup:", v30);
            objc_msgSend(v9, "setName:", v29);
            if ( (unsigned int)objc_msgSend(v29, "isEqualToString:", CFSTR("DIRECT")) )
            {
              v23 = 0;
              v25 = 0;
              v24 = v33 | 0x40;
            }
            else if ( (unsigned int)objc_msgSend(v29, "isEqualToString:", CFSTR("TAILSCALE")) )
            {
              v25 = 0;
              v24 = v33 | 0x10;
              v23 = 0x400000000LL;
            }
            else if ( (unsigned int)objc_msgSend(v29, "isEqualToString:", CFSTR("REJECT")) )
            {
              v23 = 0;
              v25 = 0;
              v24 = v33 | 0x20;
            }
            else
            {
              v31 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "policy"));
              v32 = (unsigned int)objc_msgSend(v31, "hasPrefix:", CFSTR("REJECT-"));
              objc_release(v31);
              if ( v32 )
              {
                v24 = v33 | 0x20;
                v23 = 0;
                v25 = (+[DLWRuleResult rejectOptionWithString:](
                         &OBJC_CLASS___DLWRuleResult,
                         "rejectOptionWithString:",
                         v29)
                     & 0xF) << 8;
              }
              else
              {
                v23 = 0;
                v24 = v33 | 0x10;
                v25 = 16128;
              }
            }
            objc_release(v29);
            objc_release(v30);
          }
          goto LABEL_24;
        }
      }
      v23 = 0;
      v24 = v33 | 0x40;
      v25 = 4096;
LABEL_24:
      objc_msgSend(v9, "setValue:", v25 | v23 | v24);
      objc_release(v18);
      objc_release(v8);
      goto LABEL_6;
    }
  }
LABEL_5:
  v9 = objc_retain(v7);
LABEL_6:
  objc_release(v7);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v9);
}
