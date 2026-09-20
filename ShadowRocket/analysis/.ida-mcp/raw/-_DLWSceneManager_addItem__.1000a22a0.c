// -[DLWSceneManager addItem:] @ 0x1000a22a0
void __cdecl -[DLWSceneManager addItem:](DLWSceneManager *self, SEL a2, id a3)
{
  id v4; // x20
  __int64 v5; // x0
  DLWSceneItem *v6; // x21
  NSMutableArray *v7; // x22

  v4 = objc_retain(a3);
  v5 = objc_opt_class(&OBJC_CLASS___NSDictionary);
  if ( (objc_opt_isKindOfClass(v4, v5) & 1) != 0 )
  {
    v6 = -[DLWSceneItem initWithMeta:](objc_alloc(&OBJC_CLASS___DLWSceneItem), "initWithMeta:", v4);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
    -[NSMutableArray addObject:](v7, "addObject:", v6);
    objc_release(v7);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
    -[DLWSceneItem addObject:](v6, "addObject:", v4);
  }
  objc_release(v6);
  -[DLWSceneManager synchronize](self, "synchronize");
  objc_release(v4);
}
