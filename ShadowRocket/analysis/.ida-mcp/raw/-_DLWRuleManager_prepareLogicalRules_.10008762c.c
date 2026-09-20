// -[DLWRuleManager prepareLogicalRules] @ 0x10008762c
void __cdecl -[DLWRuleManager prepareLogicalRules](DLWRuleManager *self, SEL a2)
{
  MMDB *v3; // x19
  MMDB *v4; // x22
  _QWORD *v5; // x21
  MMDB *v6; // x22
  _QWORD *v7; // x23
  NSArray *v8; // x25
  NSMutableArray *v9; // x24
  NSArray *v10; // x25
  void *v11; // x0
  void *v12; // x26
  __int64 v13; // x28
  void *i; // x19
  void *v15; // x27
  void *v16; // x0
  void *v17; // x26
  MMDB *v18; // [xsp+8h] [xbp-188h]
  __int128 v19; // [xsp+10h] [xbp-180h] BYREF
  __int128 v20; // [xsp+20h] [xbp-170h]
  __int128 v21; // [xsp+30h] [xbp-160h]
  __int128 v22; // [xsp+40h] [xbp-150h]
  _QWORD v23[4]; // [xsp+50h] [xbp-140h] BYREF
  id v24; // [xsp+70h] [xbp-120h]
  _QWORD v25[4]; // [xsp+78h] [xbp-118h] BYREF
  id v26; // [xsp+98h] [xbp-F8h]
  _BYTE v27[128]; // [xsp+A0h] [xbp-F0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager mmdb](self, "mmdb"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager asnMmdb](self, "asnMmdb"));
  v25[0] = _NSConcreteStackBlock;
  v25[1] = 3254779904LL;
  v25[2] = sub_1000878D0;
  v25[3] = &unk_10071A098;
  v18 = objc_retain(v3);
  v26 = v18;
  v5 = objc_retainBlock(v25);
  v23[0] = _NSConcreteStackBlock;
  v23[1] = 3254779904LL;
  v23[2] = sub_100087904;
  v23[3] = &unk_10071A0C8;
  v6 = objc_retain(v4);
  v24 = v6;
  v7 = objc_retainBlock(v23);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager logicalRules](self, "logicalRules"));
  v9 = objc_retainAutoreleasedReturnValue(
         +[NSMutableArray arrayWithCapacity:](
           &OBJC_CLASS___NSMutableArray,
           "arrayWithCapacity:",
           -[NSArray count](v8, "count")));
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  v10 = objc_retain(v8);
  v11 = -[NSArray countByEnumeratingWithState:objects:count:](
          v10,
          "countByEnumeratingWithState:objects:count:",
          &v19,
          v27,
          16);
  if ( !v11 )
    goto LABEL_12;
  v12 = v11;
  v13 = *(_QWORD *)v20;
  do
  {
    for ( i = 0; i != v12; i = (char *)i + 1 )
    {
      if ( *(_QWORD *)v20 != v13 )
        objc_enumerationMutation(v10);
      v15 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
      objc_msgSend(v15, "prepareWithRuleManager:geoCodeLookup:asnLookup:", self, v5, v7);
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "script"));
      if ( v16 )
      {
        objc_release(v16);
      }
      else if ( ((unsigned int)objc_msgSend(v15, "isAvailable") & 1) == 0 )
      {
        continue;
      }
      -[NSMutableArray addObject:](v9, "addObject:", v15);
    }
    v12 = -[NSArray countByEnumeratingWithState:objects:count:](
            v10,
            "countByEnumeratingWithState:objects:count:",
            &v19,
            v27,
            16);
  }
  while ( v12 );
LABEL_12:
  objc_release(v10);
  if ( -[NSMutableArray count](v9, "count") )
  {
    v17 = -[NSMutableArray copy](v9, "copy");
    -[DLWRuleManager setLogicalRules:](self, "setLogicalRules:", v17);
    objc_release(v17);
  }
  else
  {
    -[DLWRuleManager setLogicalRules:](self, "setLogicalRules:", 0);
  }
  objc_release(v9);
  objc_release(v10);
  objc_release(v7);
  objc_release(v24);
  objc_release(v5);
  objc_release(v26);
  objc_release(v6);
  objc_release(v18);
}
