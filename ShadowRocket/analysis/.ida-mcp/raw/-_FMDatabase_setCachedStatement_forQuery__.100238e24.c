// -[FMDatabase setCachedStatement:forQuery:] @ 0x100238e24
void __cdecl -[FMDatabase setCachedStatement:forQuery:](FMDatabase *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x22
  void *v9; // x21
  void *v10; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( v7 )
  {
    v8 = v7;
    v9 = objc_msgSend(v7, "copy");
    objc_release(v8);
    objc_msgSend(v6, "setQuery:", v9);
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self->_cachedStatements, "objectForKey:", v9));
    if ( !v10 )
      v10 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    objc_msgSend(v10, "addObject:", v6);
    -[NSMutableDictionary setObject:forKey:](self->_cachedStatements, "setObject:forKey:", v10, v9);
    objc_release(v10);
    objc_release(v9);
  }
  else
  {
    NSLog(&CFSTR("API misuse, -[FMDatabase setCachedStatement:forQuery:] query must not be nil").isa);
  }
  objc_release(v6);
}
