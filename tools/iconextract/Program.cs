// Extract embedded image resources (PNG/BMP/ICO) from a .NET assembly.
// Usage: dotnet run -- <assembly.dll> <outputDir>
using System;
using System.IO;
using System.Reflection;
using System.Resources;
using System.Collections;

if (args.Length < 2) { Console.WriteLine("usage: <asm> <outdir>"); return; }
string asmPath = args[0];
string outDir = args[1];
Directory.CreateDirectory(outDir);

var asm = Assembly.LoadFrom(asmPath);
int saved = 0;

foreach (var resName in asm.GetManifestResourceNames())
{
    Console.WriteLine($"[resource] {resName}");
    // Try as a .resources stream (ResourceReader) first
    if (resName.EndsWith(".resources", StringComparison.OrdinalIgnoreCase))
    {
        try
        {
            using var stream = asm.GetManifestResourceStream(resName);
            if (stream == null) continue;
            using var reader = new ResourceReader(stream);
            foreach (DictionaryEntry entry in reader)
            {
                string key = entry.Key?.ToString() ?? "unknown";
                object? val = entry.Value;
                if (val is byte[] bytes)
                {
                    saved += TrySaveImageBytes(bytes, key, resName, outDir);
                }
                else if (val is Stream imgStream)
                {
                    using var ms = new MemoryStream();
                    imgStream.CopyTo(ms);
                    saved += TrySaveImageBytes(ms.ToArray(), key, resName, outDir);
                }
                else if (val != null)
                {
                    // Named-type resources (e.g. System.Drawing types) — dump type for info
                    Console.WriteLine($"    entry {key}: {val.GetType().FullName}");
                }
            }
        }
        catch (Exception ex) { Console.WriteLine($"    (skip {resName}: {ex.Message})"); }
    }
    else
    {
        // Raw manifest resource — could be a PNG/ICO directly
        try
        {
            using var stream = asm.GetManifestResourceStream(resName);
            if (stream == null) continue;
            using var ms = new MemoryStream();
            stream.CopyTo(ms);
            saved += TrySaveImageBytes(ms.ToArray(), resName, "manifest", outDir);
        }
        catch (Exception ex) { Console.WriteLine($"    (skip {resName}: {ex.Message})"); }
    }
}

Console.WriteLine($"\nTotal images saved: {saved} -> {outDir}");

static int TrySaveImageBytes(byte[] data, string key, string container, string outDir)
{
    if (data.Length < 8) return 0;
    string? ext = null;
    // PNG
    if (data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47) ext = "png";
    // ICO (00 00 01 00)
    else if (data[0] == 0 && data[1] == 0 && data[2] == 1 && data[3] == 0) ext = "ico";
    // BMP (BM)
    else if (data[0] == 0x42 && data[1] == 0x4D) ext = "bmp";
    // GIF
    else if (data[0] == 0x47 && data[1] == 0x49 && data[2] == 0x46) ext = "gif";
    // JPG
    else if (data[0] == 0xFF && data[1] == 0xD8) ext = "jpg";
    if (ext == null) return 0;

    string safeKey = string.Join("_", key.Split(Path.GetInvalidFileNameChars()));
    if (safeKey.Length > 80) safeKey = safeKey.Substring(0, 80);
    string fname = Path.Combine(outDir, $"{safeKey}.{ext}");
    int n = 1;
    while (File.Exists(fname)) { fname = Path.Combine(outDir, $"{safeKey}_{n++}.{ext}"); }
    File.WriteAllBytes(fname, data);
    return 1;
}
