// -[DLWCertIdentityTask performWithCertIdentity:] @ 0x100169c8c
void __cdecl -[DLWCertIdentityTask performWithCertIdentity:](DLWCertIdentityTask *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableSet *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x24
  void *v9; // x28
  __int64 v10; // x23
  id v11; // x22
  NSObject *v12; // x23
  id v13; // x22
  _QWORD v14[4]; // [xsp+0h] [xbp-160h] BYREF
  id v15; // [xsp+20h] [xbp-140h]
  id v16; // [xsp+28h] [xbp-138h]
  __int128 v17; // [xsp+30h] [xbp-130h] BYREF
  __int128 v18; // [xsp+40h] [xbp-120h]
  __int128 v19; // [xsp+50h] [xbp-110h]
  __int128 v20; // [xsp+60h] [xbp-100h]
  _BYTE v21[128]; // [xsp+70h] [xbp-F0h] BYREF

  v4 = objc_retain(a3);
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWCertIdentityTask items](self, "items"));
  v6 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v17,
         v21,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v18;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v18 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(_QWORD *)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)v9);
        v11 = objc_retainBlock(*(id *)(v10 + 16));
        v12 = *(NSObject **)(v10 + 24);
        v14[0] = _NSConcreteStackBlock;
        v14[1] = 3254779904LL;
        v14[2] = sub_100169E28;
        v14[3] = &unk_100718418;
        v16 = v11;
        v15 = objc_retain(v4);
        v13 = objc_retain(v11);
        dispatch_async(v12, v14);
        objc_release(v15);
        objc_release(v16);
        objc_release(v13);
        v9 = (char *)v9 + 1;
      }
      while ( v7 != v9 );
      v7 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v17,
             v21,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  objc_release(v4);
}
