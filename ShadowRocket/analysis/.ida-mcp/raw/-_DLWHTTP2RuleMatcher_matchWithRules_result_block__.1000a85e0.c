// -[DLWHTTP2RuleMatcher matchWithRules:result:block:] @ 0x1000a85e0
void __cdecl -[DLWHTTP2RuleMatcher matchWithRules:result:block:](
        DLWHTTP2RuleMatcher *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x23
  id v9; // x19
  id v10; // x20
  __int64 v11; // x1
  void *v12; // x22

  v8 = objc_retain(a5);
  v9 = objc_retain(a4);
  v10 = objc_retain(a3);
  v12 = (void *)objc_opt_new(&OBJC_CLASS___DLWMatchContext, v11);
  objc_msgSend(v12, "setRules:", v10);
  objc_release(v10);
  objc_msgSend(v12, "setMeta:", self);
  objc_msgSend(v12, "setResult:", v9);
  objc_release(v9);
  objc_msgSend(v12, "setCompletion:", v8);
  objc_release(v8);
  objc_msgSend(v12, "start");
  objc_release(v12);
}
