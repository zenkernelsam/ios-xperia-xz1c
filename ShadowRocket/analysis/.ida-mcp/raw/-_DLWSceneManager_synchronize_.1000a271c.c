// -[DLWSceneManager synchronize] @ 0x1000a271c
bool __cdecl -[DLWSceneManager synchronize](DLWSceneManager *self, SEL a2)
{
  NSMutableArray *v3; // x21
  id v4; // x19
  bool v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager sceneFile](self, "sceneFile"));
  v5 = +[NSKeyedArchiver safe_archiveRootObject:toFile:](
         &OBJC_CLASS___NSKeyedArchiver,
         "safe_archiveRootObject:toFile:",
         v3,
         v4);
  objc_release(v4);
  objc_release(v3);
  return v5;
}
