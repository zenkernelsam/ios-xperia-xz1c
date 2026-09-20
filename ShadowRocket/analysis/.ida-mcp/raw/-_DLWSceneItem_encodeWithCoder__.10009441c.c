// -[DLWSceneItem encodeWithCoder:] @ 0x10009441c
void __cdecl -[DLWSceneItem encodeWithCoder:](DLWSceneItem *self, SEL a2, id a3)
{
  id v4; // x20
  const char *v5; // x1
  void *v6; // x8
  void *v7; // x19

  v4 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v6, self, v5));
  objc_msgSend(v4, "encodeObject:forKey:", v7, CFSTR("meta"));
  objc_release(v4);
  objc_release(v7);
}
