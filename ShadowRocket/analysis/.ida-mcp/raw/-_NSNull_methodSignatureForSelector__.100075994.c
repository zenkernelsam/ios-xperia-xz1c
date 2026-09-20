// -[NSNull methodSignatureForSelector:] @ 0x100075994
id __cdecl -[NSNull methodSignatureForSelector:](NSNull *self, SEL a2, SEL a3)
{
  NSNull *v5; // x23
  id v6; // x0
  void *v7; // x8
  id v8; // x0
  void *v9; // x8
  int ClassList; // w22
  Class *v11; // x21
  int v12; // w23
  void *v13; // x22
  __int64 v14; // x28
  __int64 v15; // x26
  objc_class *v16; // x23
  objc_class *i; // x24
  NSString *v18; // x25
  id v19; // x22
  void *v20; // x23
  __int64 v21; // x19
  void *j; // x24
  NSString *v23; // x21
  NSNull *v24; // x22
  __int64 v25; // x0
  id v26; // x22
  void *v27; // x23
  __int64 v28; // x19
  __int64 v29; // x25
  void *v30; // x24
  char v31; // w19
  id obj; // [xsp+8h] [xbp-1F8h]
  __int128 v34; // [xsp+10h] [xbp-1F0h] BYREF
  __int128 v35; // [xsp+20h] [xbp-1E0h]
  __int128 v36; // [xsp+30h] [xbp-1D0h]
  __int128 v37; // [xsp+40h] [xbp-1C0h]
  __int128 v38; // [xsp+50h] [xbp-1B0h] BYREF
  __int128 v39; // [xsp+60h] [xbp-1A0h]
  __int128 v40; // [xsp+70h] [xbp-190h]
  __int128 v41; // [xsp+80h] [xbp-180h]
  objc_super v42; // [xsp+90h] [xbp-170h] BYREF
  _BYTE v43[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v44[128]; // [xsp+120h] [xbp-E0h] BYREF

  obj = objc_retainAutoreleasedReturnValue((id)objc_opt_class(self));
  objc_sync_enter(obj);
  v42.receiver = self;
  v42.super_class = (Class)&OBJC_CLASS___NSNull;
  v5 = (NSNull *)objc_retainAutoreleasedReturnValue(-[NSNull methodSignatureForSelector:](&v42, "methodSignatureForSelector:", a3));
  if ( !v5 )
  {
    if ( !qword_1008014F8 )
    {
      v6 = objc_alloc_init((Class)&OBJC_CLASS___NSMutableSet);
      v7 = (void *)qword_1008014F0;
      qword_1008014F0 = (__int64)v6;
      objc_release(v7);
      v8 = objc_alloc_init((Class)&OBJC_CLASS___NSMutableDictionary);
      v9 = (void *)qword_1008014F8;
      qword_1008014F8 = (__int64)v8;
      objc_release(v9);
      ClassList = objc_getClassList(0, 0);
      v11 = (Class *)malloc(8LL * ClassList);
      v12 = objc_getClassList(v11, ClassList);
      v13 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
      if ( v12 >= 1 )
      {
        v14 = 0;
        v15 = (unsigned int)v12;
        do
        {
          v16 = v11[v14];
          for ( i = class_getSuperclass(v16); i; i = class_getSuperclass(i) )
          {
            if ( i == (objc_class *)objc_opt_class(&OBJC_CLASS___NSObject) )
            {
              objc_msgSend((id)qword_1008014F0, "addObject:", v16);
              break;
            }
            v18 = objc_retainAutoreleasedReturnValue(NSStringFromClass(i));
            objc_msgSend(v13, "addObject:", v18);
            objc_release(v18);
          }
          ++v14;
        }
        while ( v14 != v15 );
      }
      v40 = 0u;
      v41 = 0u;
      v38 = 0u;
      v39 = 0u;
      v19 = objc_retain(v13);
      v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v38, v44, 16);
      if ( v20 )
      {
        v21 = *(_QWORD *)v39;
        do
        {
          for ( j = 0; j != v20; j = (char *)j + 1 )
          {
            if ( *(_QWORD *)v39 != v21 )
              objc_enumerationMutation(v19);
            objc_msgSend((id)qword_1008014F0, "removeObject:", *(_QWORD *)(*((_QWORD *)&v38 + 1) + 8LL * (_QWORD)j));
          }
          v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v38, v44, 16);
        }
        while ( v20 );
      }
      objc_release(v19);
      free(v11);
      objc_release(v19);
    }
    v23 = objc_retainAutoreleasedReturnValue(NSStringFromSelector(a3));
    v24 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)qword_1008014F8, "objectForKeyedSubscript:", v23));
    if ( v24 )
    {
      v25 = objc_opt_class(&OBJC_CLASS___NSNull);
      if ( (objc_opt_isKindOfClass(v24, v25) & 1) == 0 )
      {
        v5 = v24;
LABEL_37:
        objc_release(v23);
        goto LABEL_38;
      }
      v5 = 0;
    }
    else
    {
      v36 = 0u;
      v37 = 0u;
      v34 = 0u;
      v35 = 0u;
      v26 = objc_retain((id)qword_1008014F0);
      v27 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v34, v43, 16);
      if ( v27 )
      {
        v28 = *(_QWORD *)v35;
LABEL_24:
        v29 = 0;
        while ( 1 )
        {
          if ( *(_QWORD *)v35 != v28 )
            objc_enumerationMutation(v26);
          v30 = *(void **)(*((_QWORD *)&v34 + 1) + 8 * v29);
          if ( (unsigned int)objc_msgSend(v30, "instancesRespondToSelector:", a3) )
            break;
          if ( v27 == (void *)++v29 )
          {
            v27 = objc_msgSend(v26, "countByEnumeratingWithState:objects:count:", &v34, v43, 16);
            if ( v27 )
              goto LABEL_24;
            goto LABEL_30;
          }
        }
        v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "instanceMethodSignatureForSelector:", a3));
        objc_release(v26);
        if ( !v5 )
          goto LABEL_34;
        v31 = 0;
        v24 = v5;
      }
      else
      {
LABEL_30:
        objc_release(v26);
LABEL_34:
        v24 = objc_retainAutoreleasedReturnValue(+[NSNull null](&OBJC_CLASS___NSNull, "null"));
        v5 = 0;
        v31 = 1;
      }
      objc_msgSend((id)qword_1008014F8, "setObject:forKeyedSubscript:", v24, v23);
      if ( (v31 & 1) == 0 )
        goto LABEL_37;
    }
    objc_release(v24);
    goto LABEL_37;
  }
LABEL_38:
  objc_sync_exit(obj);
  objc_release(obj);
  return objc_autoreleaseReturnValue(v5);
}
