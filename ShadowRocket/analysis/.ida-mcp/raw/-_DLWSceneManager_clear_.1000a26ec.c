// -[DLWSceneManager clear] @ 0x1000a26ec
void __cdecl -[DLWSceneManager clear](DLWSceneManager *self, SEL a2)
{
  NSMutableArray *v2; // x19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWSceneManager scenes](self, "scenes"));
  -[NSMutableArray removeAllObjects](v2, "removeAllObjects");
  objc_release(v2);
}
