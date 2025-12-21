# AmiWriter

A modular AmigaOS text editor with SVG export support.

## Building

1. **Install Dependencies**
   - Make sure you have GCC and standard AmigaOS development tools installed.
   - If using AmigaOS4, ensure your SDK is set up.

2. **Clone the Repository**
   ```sh
   git clone https://github.com/youruser/AmiWriter.git
   cd AmiWriter
   ```

3. **Build the Project**
   ```sh
   make
   ```

4. **Run AmiWriter**
   ```sh
   ./AmiWriter
   ```

## SVG Support

- AmiWriter can export documents as SVG.
- For SVG viewing on AmigaOS, you may need to install a community SVG datatype (e.g., `svg_gt.lha`).
- To install SVG datatype:
  1. Download `svg_gt.lha` from Aminet.
  2. Extract and copy files to `SYS:Classes/DataTypes/`.
  3. Reboot or refresh datatypes.

## Cleaning Up

To remove build files:
```sh
make clean
```

## Notes

- For best results, use Amiga TTF fonts installed on your system.
- If you encounter issues with SVG export or datatype support, check your AmigaOS configuration and refer to the documentation for community datatypes.

---

**Enjoy using AmiWriter!**