// -[DLWSceneManager removeItem:] @ 0x1000a235c
void __cdecl -[DLWSceneManager removeItem:](DLWSceneManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableArray *v5; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  -[NSMutableArray removeObject:](v5, "removeObject:", v4);
  objc_release(v4);
  objc_release(v5);
  -[DLWSceneManager synchronize](self, "synchronize");
}
