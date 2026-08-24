$c = Get-Content 'D:\Desktop\Patch\PLECS\HANDOVER.md' -Encoding UTF8
# line 158 (index 157) should be the UI style heading; show lines 156-160 (index 155-159)
$c[155..159]
