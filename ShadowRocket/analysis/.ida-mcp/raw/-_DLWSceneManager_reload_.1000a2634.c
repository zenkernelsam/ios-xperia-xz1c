// -[DLWSceneManager reload] @ 0x1000a2634
void __cdecl -[DLWSceneManager reload](DLWSceneManager *self, SEL a2)
{
  NSMutableArray *v3; // x20
  id v4; // x21
  id v5; // x20
  NSMutableArray *v6; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager sceneFile](self, "sceneFile"));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:objectClass:](
           &OBJC_CLASS___NSKeyedUnarchiver,
           "safe_unarchiveObjectWithFile:objectClass:",
           v4,
           objc_opt_class(&OBJC_CLASS___DLWSceneItem)));
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
    -[NSMutableArray addObjectsFromArray:](v6, "addObjectsFromArray:", v5);
    objc_release(v6);
  }
  objc_release(v5);
}
