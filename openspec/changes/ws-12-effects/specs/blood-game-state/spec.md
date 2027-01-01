## MODIFIED Requirements

### Requirement: R246 Time
The game SHALL advance time, rest and combat as in C++, except for the spells of a short rest.

#### Scenario: T592 Timer of fades and shakes
- **GIVEN** `with_demo_game`, and milliseconds given by the test
- **WHEN** the ported tests run: `GlobalTimerTest.FadeToColorLastsItsLength`, `GlobalTimerTest.FadeFromColorLastsItsLength`, `GlobalTimerTest.FadeToThenFromColor`, `GlobalTimerTest.FadeFromColorSurvivesHitches`, `GlobalTimerTest.FadeToColorSurvivesHitches`, `GlobalTimerTest.FadeToColorFallback`, `GlobalTimerTest.ScreenShakeLastsItsLength`, `GlobalTimerTest.GameTimeStopsWhileFading`
- **THEN** all of their assertions hold, and a fade of 12 ticks ends exactly with the 12th tick

#### Scenario: T593 Days, rest and time stop
- **GIVEN** a party with wounds, spells and fatigue, by day and by night
- **WHEN** a Blood test advances the time across an hour and a day, rests with each check, is interrupted, stops time for one actor and starts weather
- **THEN** time, day or night, refusals to rest, healing, spells, weather, combat counter (150 ticks after the last attack) and events are those of C++
- **AND** a rest of less than 8 hours gives back used spells, which it does not in C++ (D1088 to D1090, T817)

#### Scenario: T594 Calendar
- **GIVEN** a table of months with months of one day, the calendars of the vectors, and no table
- **WHEN** a Blood test asks for the day and month of each day of two years
- **THEN** the tokens and days are those of C++, and without a table the day is 0
