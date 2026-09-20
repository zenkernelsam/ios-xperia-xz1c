// -[DLWSceneItem group] @ 0x100094840
NSString *__cdecl -[DLWSceneItem group](DLWSceneItem *self, SEL a2)
{
  void *v2; // x8
  void *v3; // x19
  void *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v2, self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("group")));
  objc_release(v3);
  return (NSString *)objc_autoreleaseReturnValue(v4);
}
