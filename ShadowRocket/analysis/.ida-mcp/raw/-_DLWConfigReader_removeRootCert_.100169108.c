// -[DLWConfigReader removeRootCert] @ 0x100169108
void __cdecl -[DLWConfigReader removeRootCert](DLWConfigReader *self, SEL a2)
{
  id v3; // x20
  void *v4; // x0
  void *v5; // x23
  __int64 v6; // x27
  void *i; // x28
  void *v8; // x24
  void *v9; // x25
  unsigned int v10; // w26
  void *v11; // x21
  __int128 v12; // [xsp+0h] [xbp-120h] BYREF
  __int128 v13; // [xsp+10h] [xbp-110h]
  __int128 v14; // [xsp+20h] [xbp-100h]
  __int128 v15; // [xsp+30h] [xbp-F0h]
  _BYTE v16[128]; // [xsp+40h] [xbp-E0h] BYREF

  v12 = 0u;
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v3 = objc_retain(objc_retainAutoreleasedReturnValue(-[DLWConfigReader queryWithSection:](self, "queryWithSection:", CFSTR("MITM"))));
  v4 = objc_msgSend(v3, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v13;
    while ( 2 )
    {
      for ( i = 0; i != v5; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v13 != v6 )
          objc_enumerationMutation(v3);
        v8 = *(void **)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)i);
        v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("name"), (_QWORD)v12));
        v10 = (unsigned int)objc_msgSend(v9, "isEqualToString:", CFSTR("ca-p12"));
        objc_release(v9);
        if ( v10 )
        {
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", CFSTR("id")));
          -[DLWConfigReader removeObjectAtId:](self, "removeObjectAtId:", (int)objc_msgSend(v11, "intValue"));
          objc_release(v11);
          goto LABEL_11;
        }
      }
      v5 = objc_msgSend(v3, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
      if ( v5 )
        continue;
      break;
    }
  }
LABEL_11:
  objc_release(v3);
  objc_release(v3);
}
