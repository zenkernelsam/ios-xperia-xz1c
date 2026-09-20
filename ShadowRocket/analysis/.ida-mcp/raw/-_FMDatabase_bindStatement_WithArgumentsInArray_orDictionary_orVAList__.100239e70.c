// -[FMDatabase bindStatement:WithArgumentsInArray:orDictionary:orVAList:] @ 0x100239e70
bool __cdecl -[FMDatabase bindStatement:WithArgumentsInArray:orDictionary:orVAList:](
        FMDatabase *self,
        SEL a2,
        sqlite3_stmt *a3,
        id a4,
        id a5,
        char *a6)
{
  id v10; // x27
  int v11; // w0
  void *v12; // x0
  void *v13; // x25
  __int64 v14; // x24
  void *i; // x26
  __int64 v16; // x28
  void *v17; // x23
  void *v18; // x19
  __int64 v19; // x0
  __int64 v20; // x19
  id v21; // x20
  void *v22; // x27
  __int64 v23; // x28
  __int64 v24; // x24
  void *v25; // x25
  void *v26; // x23
  id v27; // x0
  id *v28; // x8
  __int64 v29; // x0
  __int64 v30; // x23
  const char *v31; // x0
  bool v32; // w19
  const char *v33; // x0
  int v35; // [xsp+14h] [xbp-14Ch]
  id v36; // [xsp+18h] [xbp-148h]
  id obj; // [xsp+20h] [xbp-140h]
  __int64 v38; // [xsp+28h] [xbp-138h]
  __int128 v39; // [xsp+30h] [xbp-130h] BYREF
  __int128 v40; // [xsp+40h] [xbp-120h]
  __int128 v41; // [xsp+50h] [xbp-110h]
  __int128 v42; // [xsp+60h] [xbp-100h]
  char *v43; // [xsp+78h] [xbp-E8h]
  _BYTE v44[128]; // [xsp+80h] [xbp-E0h] BYREF

  v36 = objc_retain(a4);
  v10 = objc_retain(a5);
  v43 = a6;
  v11 = sqlite3_bind_parameter_count(a3);
  v35 = v11;
  if ( v10 )
  {
    v41 = 0u;
    v42 = 0u;
    v39 = 0u;
    v40 = 0u;
    obj = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "allKeys"));
    v12 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v39, v44, 16);
    if ( v12 )
    {
      v13 = v12;
      LODWORD(v38) = 0;
      v14 = *(_QWORD *)v40;
      while ( 2 )
      {
        for ( i = 0; i != v13; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v40 != v14 )
            objc_enumerationMutation(obj);
          v16 = *(_QWORD *)(*((_QWORD *)&v39 + 1) + 8LL * (_QWORD)i);
          v17 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NSString), "initWithFormat:", CFSTR(":%@"), v16);
          if ( self->_traceExecution )
          {
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKey:", v16));
            NSLog(&CFSTR("%@ = %@").isa, v17, v18);
            objc_release(v18);
          }
          v19 = sqlite3_bind_parameter_index(a3, (const char *)objc_msgSend(objc_retainAutorelease(v17), "UTF8String"));
          if ( (int)v19 < 1 )
          {
            NSLog(&CFSTR("Could not find index for %@").isa, v16);
          }
          else
          {
            v20 = v19;
            v21 = v10;
            v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "objectForKey:", v16));
            v23 = -[FMDatabase bindObject:toColumn:inStatement:](self, "bindObject:toColumn:inStatement:", v22, v20, a3);
            objc_release(v22);
            if ( (_DWORD)v23 )
            {
              v33 = sqlite3_errmsg((sqlite3 *)self->_db);
              NSLog(&CFSTR("Error: unable to bind (%d, %s").isa, v23, v33);
              sqlite3_finalize(a3);
              self->_isExecutingStatement = 0;
              objc_release(v17);
              objc_release(obj);
              v25 = 0;
              v32 = 0;
              v10 = v21;
              goto LABEL_38;
            }
            LODWORD(v38) = v38 + 1;
            v10 = v21;
          }
          objc_release(v17);
        }
        v13 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v39, v44, 16);
        if ( v13 )
          continue;
        break;
      }
    }
    else
    {
      LODWORD(v38) = 0;
    }
    objc_release(obj);
    v26 = 0;
  }
  else
  {
    v24 = 0;
    v25 = 0;
    v38 = v11 & (unsigned int)~(v11 >> 31);
    while ( 1 )
    {
      v26 = v25;
      if ( v38 == v24 )
        break;
      if ( v36 && v24 < (int)objc_msgSend(v36, "count") )
      {
        v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v36, "objectAtIndex:", v24));
      }
      else
      {
        if ( !v43 )
        {
          LODWORD(v38) = v24;
          break;
        }
        v28 = (id *)v43;
        v43 += 8;
        v27 = objc_retain(*v28);
      }
      v25 = v27;
      objc_release(v26);
      if ( self->_traceExecution )
      {
        if ( (unsigned int)objc_msgSend(v25, "isKindOfClass:", +[NSData class](&OBJC_CLASS___NSData, "class")) )
          NSLog(&CFSTR("data: %ld bytes").isa, objc_msgSend(v25, "length"));
        else
          NSLog(&CFSTR("obj: %@").isa, v25);
      }
      v29 = -[FMDatabase bindObject:toColumn:inStatement:](self, "bindObject:toColumn:inStatement:", v25, ++v24, a3);
      if ( (_DWORD)v29 )
      {
        v30 = v29;
        v31 = sqlite3_errmsg((sqlite3 *)self->_db);
        NSLog(&CFSTR("Error: unable to bind (%d, %s").isa, v30, v31);
        sqlite3_finalize(a3);
        v32 = 0;
        self->_isExecutingStatement = 0;
        v10 = 0;
        goto LABEL_38;
      }
    }
    v10 = 0;
  }
  if ( (_DWORD)v38 == v35 )
  {
    v32 = 1;
  }
  else
  {
    NSLog(&CFSTR("Error: the bind count is not correct for the # of variables (executeQuery)").isa);
    sqlite3_finalize(a3);
    v32 = 0;
    self->_isExecutingStatement = 0;
  }
  v25 = v26;
LABEL_38:
  objc_release(v25);
  objc_release(v10);
  objc_release(v36);
  return v32;
}
