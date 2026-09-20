// -[NSMutableDictionary setObject:forUniqueKey:] @ 0x1001264d0
void __cdecl -[NSMutableDictionary setObject:forUniqueKey:](NSMutableDictionary *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x0
  void *v8; // x20
  void *v9; // x22
  id v10; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = v7;
  if ( v6 && v7 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKey:](self, "objectForKey:", v7));
    objc_release(v9);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary uniqueKeyForBaseKey:](self, "uniqueKeyForBaseKey:", v8));
      -[NSMutableDictionary setObject:forKey:](self, "setObject:forKey:", v6, v10);
      objc_release(v10);
    }
    else
    {
      -[NSMutableDictionary setObject:forKey:](self, "setObject:forKey:", v6, v8);
    }
  }
  objc_release(v8);
  objc_release(v6);
}
