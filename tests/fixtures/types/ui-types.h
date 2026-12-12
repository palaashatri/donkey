/* The type store the scripted Types-panel test (tests/ui/types.donkeyui, G05-T4) opens.
   `donkey-cli project type add` parses it into the project. ui_point is complete, so it can
   type a local; the int it holds is what makes the panel list more than one type. */
struct ui_point {
  int x;
  int y;
};
