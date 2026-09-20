// -[DLWGroupTester _resetPolicyGroup] @ 0x1001650ac
void __cdecl -[DLWGroupTester _resetPolicyGroup](DLWGroupTester *self, SEL a2)
{
  NSMutableArray *v3; // x20
  DLWPolicyGroup *v4; // x20
  NSArray *v5; // x21
  void *v6; // x22
  id v7; // x21
  void *v8; // x0
  void *v9; // x23
  char v10; // w27
  __int64 v11; // x22
  __int64 v12; // x26
  void *v13; // x28
  __int64 v14; // x24
  NSMutableArray *v15; // x25
  NSString *v16; // x25
  unsigned int v17; // w24
  __int128 v18; // [xsp+0h] [xbp-120h] BYREF
  __int128 v19; // [xsp+10h] [xbp-110h]
  __int128 v20; // [xsp+20h] [xbp-100h]
  __int128 v21; // [xsp+30h] [xbp-F0h]
  _BYTE v22[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester policyGroup](self, "policyGroup"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup items](v4, "items"));
  v6 = -[NSArray copy](v5, "copy");
  objc_release(v5);
  v20 = 0u;
  v21 = 0u;
  v18 = 0u;
  v19 = 0u;
  v7 = objc_retain(v6);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = 0;
    v11 = 0;
    v12 = *(_QWORD *)v19;
    do
    {
      v13 = 0;
      do
      {
        if ( *(_QWORD *)v19 != v12 )
          objc_enumerationMutation(v7);
        v14 = *(_QWORD *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v13);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester items](self, "items", (_QWORD)v18));
        -[NSMutableArray addObject:](v15, "addObject:", v14);
        objc_release(v15);
        if ( (v10 & 1) != 0 )
          goto LABEL_9;
        v16 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester lastPolicy](self, "lastPolicy"));
        v17 = -[NSString isEqualToString:](v16, "isEqualToString:", v14);
        objc_release(v16);
        if ( v17 )
        {
          -[DLWGroupTester setPolicyIndex:](self, "setPolicyIndex:", v11);
LABEL_9:
          v10 = 1;
          goto LABEL_11;
        }
        v10 = 0;
LABEL_11:
        ++v11;
        v13 = (char *)v13 + 1;
      }
      while ( v9 != v13 );
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  objc_release(v7);
  objc_release(v4);
}
