# Input and UX specification

## Input modes

The interface supports two equal input modes:

- **Controller mode:** DualShock 4 is the primary navigation device.
- **Desktop mode:** keyboard and mouse provide pointer, text entry, and shortcuts.

Input mode switches automatically on meaningful input and can be pinned in Settings.

## DualShock 4 baseline mapping

| Input | Action |
|---|---|
| Left stick / D-pad | Move focus / navigate lists |
| Cross | Activate / confirm |
| Circle | Back / cancel |
| Square | Edit/save in text preview; create file in explorer |
| L1 / R1 (text preview) | Undo / redo last saved edit (one level each) |
| Triangle | Toggle details / command palette |
| L1 / R1 | Previous / next tab or panel |
| L2 / R2 | Scroll page / editor |
| L3 | Toggle file tree focus |
| R3 | Toggle preview / secondary pane |
| Options | Main menu |
| Touchpad | Pointer mode where supported |

Mappings must be configurable. Never make a destructive action depend on a single accidental button press.

## Keyboard and mouse baseline

- Ctrl+P — quick file open
- Ctrl+Shift+P — command palette
- Ctrl+S — save
- Ctrl+F — find
- Ctrl+H — replace
- Ctrl+Z / Ctrl+Y — undo / redo
- Ctrl+Tab — next tab
- Esc — close popup / return
- F2 — rename selected file
- Mouse — pointer, selection, scrolling, drag splitters

Shortcuts are configurable and must not conflict with text entry.

## Screen layout

1. **Top bar:** project name, dirty-state indicator, input mode, status.
2. **Left pane:** workspace tree and file search.
3. **Center pane:** editor tabs and source editor.
4. **Right pane:** AI/task panel, collapsible.
5. **Bottom pane:** diagnostics, task output, operation history.

On TV-sized displays, panes must support focus-based navigation and adjustable widths. Text and focus indicators must remain readable from a couch.

## Accessibility and performance

- Visible focus ring at all times in controller mode.
- Large hit targets and readable typography.
- No hover-only actions.
- Avoid excessive animation and expensive blur effects.
- Preserve selection and editor state when switching input devices.
