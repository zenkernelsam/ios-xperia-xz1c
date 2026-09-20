// -[DLWSceneManager sceneFile] @ 0x1000a2234
id __cdecl -[DLWSceneManager sceneFile](DLWSceneManager *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  void *v4; // x21

  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(self, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByAppendingPathComponent:", CFSTR("environs.archive")));
  objc_release(v3);
  objc_release(v2);
  return objc_autoreleaseReturnValue(v4);
}
