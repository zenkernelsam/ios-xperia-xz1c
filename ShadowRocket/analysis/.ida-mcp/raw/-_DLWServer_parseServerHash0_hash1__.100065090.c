// -[DLWServer parseServerHash0:hash1:] @ 0x100065090
void __cdecl -[DLWServer parseServerHash0:hash1:](DLWServer *self, SEL a2, unsigned __int64 *a3, unsigned __int64 *a4)
{
  DLWServer *v4; // x20
  void *v5; // x22
  void *v6; // x0
  void *v7; // x24
  __int64 v8; // x27
  __int64 v9; // x23
  __int64 v10; // x26
  void *v11; // x25
  void *v12; // x19
  void *v13; // x21
  __int64 v14; // x0
  __int64 v15; // x0
  void *v16; // x20
  void *v17; // x19
  void *v18; // x0
  void *v19; // x28
  __int64 v20; // x22
  void *i; // x27
  void *v22; // x0
  unsigned __int64 *v23; // [xsp+0h] [xbp-200h]
  DLWServer *v25; // [xsp+10h] [xbp-1F0h]
  __int64 v26; // [xsp+18h] [xbp-1E8h]
  __int128 v27; // [xsp+20h] [xbp-1E0h] BYREF
  __int128 v28; // [xsp+30h] [xbp-1D0h]
  __int128 v29; // [xsp+40h] [xbp-1C0h]
  __int128 v30; // [xsp+50h] [xbp-1B0h]
  __int128 v31; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v32; // [xsp+70h] [xbp-190h]
  __int128 v33; // [xsp+80h] [xbp-180h]
  __int128 v34; // [xsp+90h] [xbp-170h]
  _BYTE v35[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v36[128]; // [xsp+120h] [xbp-E0h] BYREF

  v23 = a3;
  v4 = self;
  v31 = 0u;
  v32 = 0u;
  v33 = 0u;
  v34 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend((id)objc_opt_class(self), "properties"));
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v31, v36, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = 0;
    v9 = 0;
    v10 = *(_QWORD *)v32;
    v25 = v4;
    do
    {
      v11 = 0;
      do
      {
        if ( *(_QWORD *)v32 != v10 )
          objc_enumerationMutation(v5);
        v12 = *(void **)(*((_QWORD *)&v31 + 1) + 8LL * (_QWORD)v11);
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServer valueForKey:](v4, "valueForKey:", v12, v23));
        if ( v13 )
        {
          v14 = objc_opt_class(&OBJC_CLASS___NSNumber);
          if ( (objc_opt_isKindOfClass(v13, v14) & 1) != 0 )
          {
            if ( ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("updated")) & 1) != 0
              || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("ping")) & 1) != 0
              || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("flag")) & 1) != 0
              || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("folded")) & 1) != 0
              || (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("weight")) )
            {
              v8 ^= (unsigned int)objc_msgSend(v13, "unsignedIntValue") + 1;
            }
            else
            {
              v9 ^= (unsigned int)objc_msgSend(v13, "unsignedIntValue") + 1;
            }
          }
          else
          {
            v15 = objc_opt_class(&OBJC_CLASS___NSDictionary);
            if ( (objc_opt_isKindOfClass(v13, v15) & 1) != 0 )
            {
              v26 = v8;
              v16 = v5;
              v29 = 0u;
              v30 = 0u;
              v27 = 0u;
              v28 = 0u;
              v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "objectEnumerator"));
              v18 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v27, v35, 16);
              if ( v18 )
              {
                v19 = v18;
                v20 = *(_QWORD *)v28;
                do
                {
                  for ( i = 0; i != v19; i = (char *)i + 1 )
                  {
                    if ( *(_QWORD *)v28 != v20 )
                      objc_enumerationMutation(v17);
                    v9 ^= (unsigned __int64)objc_msgSend(*(id *)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i), "hash");
                  }
                  v19 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v27, v35, 16);
                }
                while ( v19 );
              }
              objc_release(v17);
              v5 = v16;
              v4 = v25;
              v8 = v26;
            }
            else if ( ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("updated")) & 1) != 0
                   || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("ping")) & 1) != 0
                   || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("flag")) & 1) != 0
                   || ((unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("folded")) & 1) != 0
                   || (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("weight")) )
            {
              v8 ^= (unsigned __int64)objc_msgSend(v13, "hash");
            }
            else
            {
              v9 ^= (unsigned __int64)objc_msgSend(v13, "hash");
            }
          }
        }
        objc_release(v13);
        v11 = (char *)v11 + 1;
      }
      while ( v11 != v7 );
      v22 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v31, v36, 16);
      v7 = v22;
    }
    while ( v22 );
  }
  else
  {
    v8 = 0;
    v9 = 0;
  }
  objc_release(v5);
  *v23 ^= -[DLWServer integerToHash:](v4, "integerToHash:", v9);
  *a4 ^= -[DLWServer integerToHash:](v4, "integerToHash:", v9 ^ v8);
}
