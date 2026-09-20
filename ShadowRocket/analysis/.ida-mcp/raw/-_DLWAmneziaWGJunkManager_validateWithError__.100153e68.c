// -[DLWAmneziaWGJunkManager validateWithError:] @ 0x100153e68
bool __cdecl -[DLWAmneziaWGJunkManager validateWithError:](DLWAmneziaWGJunkManager *self, SEL a2, id *a3)
{
  char *v5; // x22
  NSMutableArray *v6; // x19
  char *v7; // x24
  NSNumber *v8; // x23
  NSMutableArray *v9; // x21
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x27
  void *i; // x20
  void *v14; // x0
  __int64 v15; // x26
  id v16; // x0
  int v17; // w3
  int v18; // w4
  int v19; // w5
  int v20; // w6
  int v21; // w7
  void *v22; // x24
  NSNumber *v24; // x24
  void *v25; // x0
  void *v26; // x22
  __int64 v27; // x20
  void *j; // x23
  int v29; // w3
  int v30; // w4
  int v31; // w5
  int v32; // w6
  int v33; // w7
  bool v34; // w23
  id v35; // x0
  char v37; // [xsp+0h] [xbp-200h]
  id *v38; // [xsp+8h] [xbp-1F8h]
  __int128 v39; // [xsp+10h] [xbp-1F0h] BYREF
  __int128 v40; // [xsp+20h] [xbp-1E0h]
  __int128 v41; // [xsp+30h] [xbp-1D0h]
  __int128 v42; // [xsp+40h] [xbp-1C0h]
  id v43; // [xsp+58h] [xbp-1A8h] BYREF
  __int128 v44; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v45; // [xsp+70h] [xbp-190h]
  __int128 v46; // [xsp+80h] [xbp-180h]
  __int128 v47; // [xsp+90h] [xbp-170h]
  _BYTE v48[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v49[128]; // [xsp+120h] [xbp-E0h] BYREF

  v5 = (char *)-[NSMutableArray count](self->_tagGenerators, "count");
  v6 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithCapacity:](&OBJC_CLASS___NSMutableArray, "arrayWithCapacity:", v5));
  if ( v5 )
  {
    v7 = v5;
    do
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 0));
      -[NSMutableArray addObject:](v6, "addObject:", v8);
      objc_release(v8);
      --v7;
    }
    while ( v7 );
  }
  v46 = 0u;
  v47 = 0u;
  v44 = 0u;
  v45 = 0u;
  v9 = objc_retain(self->_tagGenerators);
  v10 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v9,
          "countByEnumeratingWithState:objects:count:",
          &v44,
          v49,
          16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v45;
    v38 = a3;
    while ( 2 )
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v45 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v44 + 1) + 8LL * (_QWORD)i);
        v43 = 0;
        v15 = (__int64)objc_msgSend(v14, "nameIndexWithError:", &v43);
        v16 = objc_retain(v43);
        v22 = v16;
        if ( v16 )
        {
          if ( v38 )
          {
            v35 = objc_retainAutorelease(v16);
            *v38 = v22;
          }
LABEL_28:
          objc_release(v22);
LABEL_30:
          v34 = 0;
          goto LABEL_31;
        }
        if ( v15 < 1 || v15 > (unsigned __int64)v5 )
        {
          sub_100153C48((int)v38, 3, CFSTR("junk packet index should be consecutive"), v17, v18, v19, v20, v21, v37);
          goto LABEL_28;
        }
        v24 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithBool:](&OBJC_CLASS___NSNumber, "numberWithBool:", 1));
        -[NSMutableArray setObject:atIndexedSubscript:](v6, "setObject:atIndexedSubscript:", v24, v15 - 1);
        objc_release(v24);
      }
      v11 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v9,
              "countByEnumeratingWithState:objects:count:",
              &v44,
              v49,
              16);
      LODWORD(a3) = (_DWORD)v38;
      if ( v11 )
        continue;
      break;
    }
  }
  objc_release(v9);
  v41 = 0u;
  v42 = 0u;
  v39 = 0u;
  v40 = 0u;
  v9 = objc_retain(v6);
  v25 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
          v9,
          "countByEnumeratingWithState:objects:count:",
          &v39,
          v48,
          16);
  if ( v25 )
  {
    v26 = v25;
    v27 = *(_QWORD *)v40;
    while ( 2 )
    {
      for ( j = 0; j != v26; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v40 != v27 )
          objc_enumerationMutation(v9);
        if ( ((unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v39 + 1) + 8LL * (_QWORD)j), "boolValue") & 1) == 0 )
        {
          sub_100153C48((int)a3, 4, CFSTR("junk packet index should be consecutive"), v29, v30, v31, v32, v33, v37);
          goto LABEL_30;
        }
      }
      v26 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
              v9,
              "countByEnumeratingWithState:objects:count:",
              &v39,
              v48,
              16);
      v34 = 1;
      if ( v26 )
        continue;
      break;
    }
  }
  else
  {
    v34 = 1;
  }
LABEL_31:
  objc_release(v9);
  objc_release(v6);
  return v34;
}
