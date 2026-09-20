// -[DLWRoutingManager parseScene] @ 0x10014bcb4
void __cdecl -[DLWRoutingManager parseScene](DLWRoutingManager *self, SEL a2)
{
  id v3; // x20
  void *v4; // x21
  NSString *v5; // x20
  DLWSceneManager *v6; // x20
  __int64 v7; // x1
  DLWSceneManager *v8; // x20
  DLWSceneManager *v9; // x20
  id v10; // x21

  v3 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKey:", CFSTR("group.com.liguangming.GlobalRoutingMethod")));
  -[DLWRoutingManager setRouting:](self, "setRouting:", v4);
  objc_release(v4);
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager routing](self, "routing"));
  LODWORD(v4) = -[NSString isEqualToString:](v5, "isEqualToString:", CFSTR("Scene"));
  objc_release(v5);
  if ( (_DWORD)v4 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
    objc_release(v6);
    if ( v6 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
      -[DLWSceneManager reload](v8, "reload");
    }
    else
    {
      v8 = (DLWSceneManager *)objc_opt_new(&OBJC_CLASS___DLWSceneManager, v7);
      -[DLWRoutingManager setSceneManager:](self, "setSceneManager:", v8);
    }
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager sceneManager](self, "sceneManager"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager lookupScene](v9, "lookupScene"));
    -[DLWRoutingManager setScene:](self, "setScene:", v10);
    objc_release(v10);
    objc_release(v9);
  }
  else
  {
    -[DLWRoutingManager setScene:](self, "setScene:", 0);
  }
}
