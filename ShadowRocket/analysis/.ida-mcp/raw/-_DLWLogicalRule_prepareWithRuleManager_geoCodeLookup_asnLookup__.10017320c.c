// -[DLWLogicalRule prepareWithRuleManager:geoCodeLookup:asnLookup:] @ 0x10017320c
void __cdecl -[DLWLogicalRule prepareWithRuleManager:geoCodeLookup:asnLookup:](
        DLWLogicalRule *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x21
  NSArray *v11; // x23
  NSArray *v12; // x23
  NSArray *v13; // x22
  void *v14; // x0
  void *v15; // x23
  __int64 v16; // x25
  void *v17; // x27
  void *v18; // x24
  __int64 v19; // x0
  __int128 v20; // [xsp+0h] [xbp-120h] BYREF
  __int128 v21; // [xsp+10h] [xbp-110h]
  __int128 v22; // [xsp+20h] [xbp-100h]
  __int128 v23; // [xsp+30h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+48h] [xbp-D8h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  -[DLWLogicalRule setGeoCodeLookup:](self, "setGeoCodeLookup:", v9);
  -[DLWLogicalRule setAsnLookup:](self, "setAsnLookup:", v10);
  if ( -[DLWLogicalRule operator](self, "operator") == 23
    && (v11 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule originArguments](self, "originArguments")),
        objc_release(v11),
        !v11) )
  {
    -[DLWLogicalRule prepareRuleSetWithRuleManager:](self, "prepareRuleSetWithRuleManager:", v8);
  }
  else if ( -[DLWLogicalRule operator](self, "operator") == 24 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule originArguments](self, "originArguments"));
    objc_release(v12);
    if ( !v12 )
      -[DLWLogicalRule prepareDomainSetWithRuleManager:](self, "prepareDomainSetWithRuleManager:", v8);
  }
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v13 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
  v14 = -[NSArray countByEnumeratingWithState:objects:count:](
          v13,
          "countByEnumeratingWithState:objects:count:",
          &v20,
          v24,
          16);
  if ( v14 )
  {
    v15 = v14;
    v16 = *(_QWORD *)v21;
    do
    {
      v17 = 0;
      do
      {
        if ( *(_QWORD *)v21 != v16 )
          objc_enumerationMutation(v13);
        v18 = *(void **)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)v17);
        v19 = objc_opt_class(&OBJC_CLASS___DLWLogicalRule);
        if ( (objc_opt_isKindOfClass(v18, v19) & 1) != 0 )
          objc_msgSend(v18, "prepareWithRuleManager:geoCodeLookup:asnLookup:", v8, v9, v10);
        v17 = (char *)v17 + 1;
      }
      while ( v15 != v17 );
      v15 = -[NSArray countByEnumeratingWithState:objects:count:](
              v13,
              "countByEnumeratingWithState:objects:count:",
              &v20,
              v24,
              16);
    }
    while ( v15 );
  }
  objc_release(v13);
  objc_release(v10);
  objc_release(v9);
  objc_release(v8);
}
