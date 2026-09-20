// -[DLWSceneItem routing] @ 0x100094768
NSString *__cdecl -[DLWSceneItem routing](DLWSceneItem *self, SEL a2)
{
  void *v2; // x8
  void *v3; // x19
  __CFString *v4; // x0
  __CFString *v5; // x20
  __CFString *v6; // x21
  __CFString *v7; // x0

  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend_meta(v2, self, a2));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "objectForKeyedSubscript:", CFSTR("routing")));
  v5 = v4;
  if ( v4 )
    v6 = v4;
  else
    v6 = CFSTR("Config");
  v7 = objc_retainAutoreleaseReturnValue(v6);
  objc_release(v5);
  objc_release(v3);
  return &v6->isa;
}
