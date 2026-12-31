# Command palette catalog

The editable palette configuration lives at `data/command_palette.toml`. Builds seed
the runtime data directory from the shipped default without overwriting an existing
file. If the config is absent at startup, WatchTome creates it with the built-in
defaults. Edit its command IDs to change what appears or their order, then restart
WatchTome. If the file cannot be read, WatchTome uses the built-in defaults.

This is the catalog of commands that can be enabled there. Names, descriptions,
eligibility, and behavior are registered in `src/main.cpp`; changes to that registry
should be reflected here.

## Windows to open or focus

| ID | Label | Description |
| --- | --- | --- |
| `window.collection` | Collection | Open or focus the watch collection |
| `window.watch_form` | Add / Edit Watch | Open the watch form |
| `window.journal` | Journal | Open or focus the wear journal |
| `window.watch_database` | Watch Database | Open or focus the editable watch table |
| `window.calibre_database` | Calibre Database | Open or focus the movement database |
| `window.calibre_form` | Calibre Form | Open or focus the add/edit calibre form |
| `window.collection_trends` | Collection Trends | Open or focus collection trends |
| `window.collection_value` | Collection Value | Open or focus collection value |
| `window.market_trends` | Market Trends | Open or focus market trends |
| `window.movement_health` | Movement Health | Open or focus movement health |
| `window.themes` | Themes | Open or focus theme settings |
| `window.keybindings` | Keybindings | Open or focus keyboard shortcuts |

## Sections

Sections are available only while their corresponding window is focused and open.

| Window | ID | Label | Description |
| --- | --- | --- | --- |
| `Collection` | `collection.filter` | Watch filter | Focus the collection filter |
| `Collection` | `collection.watches` | Watch list | Focus the watches list |
| `Collection` | `collection.details` | Watch details | Focus the selected watch details |
| `Journal` | `journal.calendar` | Calendar | Focus the journal calendar |
| `Journal` | `journal.day_details` | Day details | Focus the selected day's details |
| `Journal` | `journal.worn_filter` | Worn watches filter | Focus the worn watches filter |
| `Journal` | `journal.worn_watches` | Worn watches | Focus the worn watches list |
| `Journal` | `journal.notes` | Notes | Focus the journal notes |
| `WatchDatabase` | `watch_database.filter` | Watch filter | Focus the database filter |
| `WatchDatabase` | `watch_database.table` | Watch table | Focus the editable watch table |
| `CalibreDatabase` | `calibre_database.filter` | Calibre filter | Focus the calibre filter |
| `CalibreDatabase` | `calibre_database.details` | Calibre details | Focus the selected calibre details |
| `MarketTrends` | `market_trends.graph` | Price graph | Focus the price graph |
| `MarketTrends` | `market_trends.entries` | Price entries | Focus the price entries list |
| `MovementHealth` | `movement_health.graph` | Movement graph | Focus the movement graph |
| `MovementHealth` | `movement_health.readings` | Readings | Focus the movement readings list |
| `CollectionTrends` | `collection_trends.charts` | Trend charts | Focus the collection trend charts |
| `CollectionValue` | `collection_value.table` | Value table | Focus the watch value table |
| `CollectionValue` | `collection_value.brands` | Brand totals | Focus the brand totals |
| `Themes` | `themes.list` | Theme list | Focus the theme list |

## Window actions

Actions appear only in the configured window context. Market-trend actions are also
available while the price-entry form is focused; movement-health actions are also
available while the reading form is focused.

| Window | ID | Label | Description |
| --- | --- | --- | --- |
| `Collection` | `watch.edit` | Edit Watch | Edit the selected watch |
| `Collection` | `watch.delete` | Delete Watch | Delete the selected watch |
| `AddWatch` | `watch_form.save` | Save Watch Form | Submit Add/Edit Watch form |
| `AddWatch` | `watch_form.browse_image` | Browse for Image | Open image file picker |
| `AddWatch` | `watch_form.pick_calibre` | Watch Form: Pick Calibre from DB | Choose calibre from Calibre Database |
| `Journal` | `journal.previous_month` | Journal: Previous Month | Go back one month |
| `Journal` | `journal.next_month` | Journal: Next Month | Go forward one month |
| `Journal` | `journal.today` | Journal: Today | Jump to today |
| `CalibreDatabase` | `calibre_database.edit` | Calibre Database: Edit Calibre | Edit the selected calibre |
| `CalibreDatabase` | `calibre_database.delete` | Calibre Database: Delete Calibre | Delete the selected calibre |
| `CalibreDatabase` | `calibre_database.previous` | Calibre Database: Previous Calibre | Select previous calibre |
| `CalibreDatabase` | `calibre_database.next` | Calibre Database: Next Calibre | Select next calibre |
| `CalibreDatabase` | `calibre_database.new_watch` | Calibre Database: New Watch with Calibre | Create a watch using this calibre |
| `CalibreForm` | `calibre_form.save` | Calibre Form: Save | Save the calibre form |
| `CalibreForm` | `calibre_form.cancel` | Calibre Form: Cancel | Close the calibre form |
| `CalibreForm` | `calibre_form.browse_image` | Calibre Form: Browse Image | Browse for a calibre image |
| `MarketTrends` | `market_trends.add_price` | Market Trends: Add Price | Open price entry form |
| `MarketTrends` | `market_trends.submit_price` | Market Trends: Submit Price | Save the price form |
| `MarketTrends` | `market_trends.cancel_price` | Market Trends: Cancel Price | Close the price form |
| `MarketTrends` | `market_trends.edit_price` | Market Trends: Edit Price | Edit the selected price entry |
| `MarketTrends` | `market_trends.delete_price` | Market Trends: Delete Price | Delete the selected price entry |
| `MarketTrends` | `market_trends.previous_watch` | Market Trends: Previous Watch | View previous watch's prices |
| `MarketTrends` | `market_trends.next_watch` | Market Trends: Next Watch | View next watch's prices |
| `MarketTrends` | `market_trends.previous_price` | Market Trends: Previous Price | Select previous price entry |
| `MarketTrends` | `market_trends.next_price` | Market Trends: Next Price | Select next price entry |
| `MarketTrends` | `market_trends.form_previous_watch` | Market Trends: Form Prev Watch | Choose previous watch in form |
| `MarketTrends` | `market_trends.form_next_watch` | Market Trends: Form Next Watch | Choose next watch in form |
| `MovementHealth` | `movement_health.add_reading` | Movement Health: Add Reading | Open reading entry form |
| `MovementHealth` | `movement_health.submit_reading` | Movement Health: Submit Reading | Save the reading form |
| `MovementHealth` | `movement_health.cancel_reading` | Movement Health: Cancel Reading | Close the reading form |
| `MovementHealth` | `movement_health.edit_reading` | Movement Health: Edit Reading | Edit the selected reading |
| `MovementHealth` | `movement_health.delete_reading` | Movement Health: Delete Reading | Delete the selected reading |
| `MovementHealth` | `movement_health.previous_watch` | Movement Health: Previous Watch | View previous watch's readings |
| `MovementHealth` | `movement_health.next_watch` | Movement Health: Next Watch | View next watch's readings |
| `MovementHealth` | `movement_health.previous_reading` | Movement Health: Previous Reading | Select previous reading |
| `MovementHealth` | `movement_health.next_reading` | Movement Health: Next Reading | Select next reading |
| `MovementHealth` | `movement_health.form_previous_watch` | Movement Health: Form Prev Watch | Choose previous watch in form |
| `MovementHealth` | `movement_health.form_next_watch` | Movement Health: Form Next Watch | Choose next watch in form |

## Global actions

| ID | Label | Description |
| --- | --- | --- |
| `collection.save` | Save Collection | Save data to disk |
| `palette.quit` | Quit | Exit the application (shown when searching for “quit” or “exit”) |
