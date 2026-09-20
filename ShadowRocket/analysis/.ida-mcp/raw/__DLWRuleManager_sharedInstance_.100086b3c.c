// +[DLWRuleManager sharedInstance] @ 0x100086b3c
DLWRuleManager *__cdecl +[DLWRuleManager sharedInstance](id a1, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100086B80(a1, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "currentManager"));
  objc_release(v2);
  return (DLWRuleManager *)objc_autoreleaseReturnValue(v3);
}
