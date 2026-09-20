// -[DLWRuleManager parseHttpHosts:] @ 0x10008d694
void __cdecl -[DLWRuleManager parseHttpHosts:](DLWRuleManager *self, SEL a2, id a3)
{
  void *v4; // x19
  __int64 v5; // x1
  void *v6; // x21
  id v7; // x25
  void *v8; // x0
  void *v9; // x23
  __int64 v10; // x24
  void *v11; // x21
  void *v12; // x26
  void *v13; // x19
  NSCharacterSet *v14; // x27
  void *v15; // x28
  NSData *v16; // x26
  DLWDomainTrie *v17; // x27
  void *v18; // x26
  char *v19; // x0
  char *v20; // x26
  void *v21; // x27
  void *v22; // x26
  void *v23; // x0
  DLWDomainTrie *v24; // x19
  id v25; // [xsp+8h] [xbp-138h]
  __int128 v26; // [xsp+10h] [xbp-130h] BYREF
  __int128 v27; // [xsp+20h] [xbp-120h]
  __int128 v28; // [xsp+30h] [xbp-110h]
  __int128 v29; // [xsp+40h] [xbp-100h]
  unsigned int v30; // [xsp+5Ch] [xbp-E4h] BYREF
  _BYTE v31[128]; // [xsp+60h] [xbp-E0h] BYREF

  v30 = 0;
  v25 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v25, "componentsSeparatedByString:", CFSTR(",")));
  v6 = (void *)objc_opt_new(&OBJC_CLASS___DLWDomainTrie, v5);
  -[DLWRuleManager setHttpHostsTrie:](self, "setHttpHostsTrie:", v6);
  objc_release(v6);
  v28 = 0u;
  v29 = 0u;
  v26 = 0u;
  v27 = 0u;
  v7 = objc_retain(v4);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v26, v31, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v27;
    do
    {
      v11 = 0;
      do
      {
        if ( *(_QWORD *)v27 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)v11);
        v13 = objc_autoreleasePoolPush();
        v14 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                  &OBJC_CLASS___NSCharacterSet,
                  "whitespaceAndNewlineCharacterSet"));
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v14));
        objc_release(v14);
        if ( ((unsigned int)objc_msgSend(v15, "isEqualToString:", CFSTR("*")) & 1) != 0
          || (unsigned int)objc_msgSend(v15, "isEqualToString:", CFSTR(".*")) )
        {
          v30 = 5242881;
          v16 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", &v30, 4));
          v17 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpHostsTrie](self, "httpHostsTrie"));
          -[DLWDomainTrie insertDomain:data:](v17, "insertDomain:data:", v15, v16);
LABEL_9:
          objc_release(v17);
          objc_release(v16);
          goto LABEL_10;
        }
        if ( (unsigned __int64)objc_msgSend(v15, "length") >= 3
          && ((unsigned int)objc_msgSend(v15, "containsString:", CFSTR("/")) & 1) == 0 )
        {
          HIWORD(v30) = 80;
          if ( ((unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("-")) & 1) != 0
            || ((unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("—")) & 1) != 0
            || (unsigned int)objc_msgSend(v15, "hasPrefix:", CFSTR("–")) )
          {
            LOWORD(v30) = 0;
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "substringFromIndex:", 1));
            objc_release(v15);
            v15 = v18;
          }
          else
          {
            LOWORD(v30) = 1;
          }
          v19 = (char *)objc_msgSend(v15, "rangeOfString:", CFSTR(":"));
          if ( v19 != (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v20 = v19;
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "substringFromIndex:", v19 + 1));
            HIWORD(v30) = (unsigned __int16)objc_msgSend(v21, "intValue");
            v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "substringToIndex:", v20));
            objc_release(v15);
            objc_release(v21);
            v15 = v22;
          }
          v16 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpHostsTrie](self, "httpHostsTrie"));
          v17 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:", v30));
          -[NSData insertDomain:data:head:](v16, "insertDomain:data:head:", v15, v17, (_WORD)v30 == 0);
          goto LABEL_9;
        }
LABEL_10:
        objc_release(v15);
        objc_autoreleasePoolPop(v13);
        v11 = (char *)v11 + 1;
      }
      while ( v9 != v11 );
      v23 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v26, v31, 16);
      v9 = v23;
    }
    while ( v23 );
  }
  objc_release(v7);
  v24 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager httpHostsTrie](self, "httpHostsTrie"));
  -[DLWDomainTrie cleanup](v24, "cleanup");
  objc_release(v24);
  objc_release(v7);
  objc_release(v25);
}
