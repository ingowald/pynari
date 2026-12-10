;; emacs settings matching .clang-format (2-space indents, no tabs,
;; namespace contents indented). For format-on-save, install the
;; clang-format package and enable `clang-format-on-save-mode' (or
;; run M-x clang-format-buffer).
((c-mode   . ((c-basic-offset . 2) (indent-tabs-mode . nil) (fill-column . 80)))
 (c++-mode . ((c-basic-offset . 2) (indent-tabs-mode . nil) (fill-column . 80)
              (eval . (c-set-offset 'innamespace '+))))
 (cuda-mode . ((c-basic-offset . 2) (indent-tabs-mode . nil))))
