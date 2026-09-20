// -[DLWSceneItem objectForKeyedSubscript:] @ 0x100094970
id __cdecl -[DLWSceneItem objectForKeyedSubscript:](DLWSceneItem *self, SEL a2, id a3)
{
  id v4; // x20
  const char *v5; // x1
  void *v6; // x8
  void *v7; // x19
  void *v8; // x21

  v4 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v6, self, v5));
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectForKeyedSubscript:", v4));
  objc_release(v4);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v8);
}
