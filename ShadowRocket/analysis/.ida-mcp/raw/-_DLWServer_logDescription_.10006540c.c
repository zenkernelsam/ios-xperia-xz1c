// -[DLWServer logDescription] @ 0x10006540c
id __cdecl -[DLWServer logDescription](DLWServer *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServer toDictionaryWithFilter:](self, "toDictionaryWithFilter:", 1));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "logDescription"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
