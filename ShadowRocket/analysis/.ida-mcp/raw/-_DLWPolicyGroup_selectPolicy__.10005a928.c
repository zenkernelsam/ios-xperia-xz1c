// -[DLWPolicyGroup selectPolicy:] @ 0x10005a928
bool __cdecl -[DLWPolicyGroup selectPolicy:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x19
  NSArray *v5; // x20
  void *v6; // x22
  id v7; // x20
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x23
  void *i; // x24
  bool v12; // w21
  DLWGroupTester *v13; // x21
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup items](self, "items"));
  v6 = -[NSArray copy](v5, "copy");
  objc_release(v5);
  v17 = 0u;
  v18 = 0u;
  v15 = 0u;
  v16 = 0u;
  v7 = objc_retain(v6);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v16;
    while ( 2 )
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v10 )
          objc_enumerationMutation(v7);
        if ( !objc_msgSend(*(id *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i), "caseInsensitiveCompare:", v4, (_QWORD)v15) )
        {
          -[DLWPolicyGroup setSelectedName:](self, "setSelectedName:", v4);
          v13 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup tester](self, "tester"));
          -[DLWGroupTester reset](v13, "reset");
          objc_release(v13);
          v12 = 1;
          goto LABEL_11;
        }
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      if ( v9 )
        continue;
      break;
    }
  }
  v12 = 0;
LABEL_11:
  objc_release(v7);
  objc_release(v7);
  objc_release(v4);
  return v12;
}
