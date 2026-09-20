// -[DLWRuleManager preRuleOfDomain:] @ 0x100090d64
id __cdecl -[DLWRuleManager preRuleOfDomain:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x22
  void *v6; // x20
  id v7; // x21
  NSArray *v8; // x23
  NSUInteger v9; // x24
  NSArray *v10; // x23
  void *v11; // x0
  void *v12; // x24
  __int64 v13; // x26
  void *i; // x27
  void *v15; // x25
  id v16; // x24
  void *v17; // x22
  void *v18; // x22
  void *v19; // x0
  __int128 v21; // [xsp+0h] [xbp-120h] BYREF
  __int128 v22; // [xsp+10h] [xbp-110h]
  __int128 v23; // [xsp+20h] [xbp-100h]
  __int128 v24; // [xsp+30h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+48h] [xbp-D8h] BYREF

  v4 = objc_retain(a3);
  if ( (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)1
    || (void *)-[DLWRuleManager routingType](self, "routingType") == (void *)2 )
  {
    v5 = -[DLWRuleManager newRoutingResult](self, "newRoutingResult");
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "lowercaseString"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfDomain:](self, "ruleOfDomain:", v4));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager logicalRules](self, "logicalRules"));
    v9 = -[NSArray count](v8, "count");
    objc_release(v8);
    if ( v9 )
    {
      v23 = 0u;
      v24 = 0u;
      v21 = 0u;
      v22 = 0u;
      v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager logicalRules](self, "logicalRules", 0));
      v11 = -[NSArray countByEnumeratingWithState:objects:count:](
              v10,
              "countByEnumeratingWithState:objects:count:",
              &v21,
              v25,
              16);
      if ( v11 )
      {
        v12 = v11;
        v13 = *(_QWORD *)v22;
        while ( 2 )
        {
          for ( i = 0; i != v12; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v22 != v13 )
              objc_enumerationMutation(v10);
            v15 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
            if ( ((unsigned int)objc_msgSend(v15, "matchDomain:", v6) & 1) != 0 )
            {
              v16 = -[DLWRuleManager newRuleResult](self, "newRuleResult");
              v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "description"));
              objc_msgSend(v16, "setQuery:", v17);
              objc_release(v17);
              objc_msgSend(v16, "setValue:", objc_msgSend(v15, "value"));
              v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "script"));
              objc_msgSend(v16, "setScript:", v18);
              objc_release(v18);
              LODWORD(v18) = (unsigned int)objc_msgSend(v16, "order");
              if ( (unsigned int)v18 >= (unsigned int)objc_msgSend(v7, "order") )
                v19 = v7;
              else
                v19 = v16;
              v5 = objc_retain(v19);
              objc_release(v16);
              objc_release(v10);
              goto LABEL_19;
            }
          }
          v12 = -[NSArray countByEnumeratingWithState:objects:count:](
                  v10,
                  "countByEnumeratingWithState:objects:count:",
                  &v21,
                  v25,
                  16);
          if ( v12 )
            continue;
          break;
        }
      }
      objc_release(v10);
    }
    v5 = objc_retain(v7);
LABEL_19:
    objc_release(v7);
    objc_release(v6);
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
