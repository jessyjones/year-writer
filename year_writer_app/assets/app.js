var ARM_ENDPOINT_PATH = "/arm";
var MAXIMUM_TEXT_LENGTH = 8;
var POSITIONS_PER_DIGIT = 15;
var NUMBER_OF_COLUMNS_PER_DIGIT = 3;
var NUMBER_OF_ROWS_PER_DIGIT = 5;
var EXTRA_SHUTTER_SECONDS = 5;
var SLOT_MILLISECONDS = 350;
var GAP_MILLISECONDS = 1000;
var COUNTDOWN_MILLISECONDS = 3000;

var CHARACTER_FONT = {
  "0": ["###", "#.#", "#.#", "#.#", "###"],
  "1": [".#.", "##.", ".#.", ".#.", "###"],
  "2": ["###", "..#", "###", "#..", "###"],
  "3": ["###", "..#", "###", "..#", "###"],
  "4": ["#.#", "#.#", "###", "..#", "..#"],
  "5": ["###", "#..", "###", "..#", "###"],
  "6": ["###", "#..", "###", "#.#", "###"],
  "7": ["###", "..#", "..#", "..#", "..#"],
  "8": ["###", "#.#", "###", "#.#", "###"],
  "9": ["###", "#.#", "###", "..#", "###"],
  "A": [".#.", "#.#", "###", "#.#", "#.#"],
  "B": ["##.", "#.#", "##.", "#.#", "##."],
  "C": [".##", "#..", "#..", "#..", ".##"],
  "D": ["##.", "#.#", "#.#", "#.#", "##."],
  "E": ["###", "#..", "##.", "#..", "###"],
  "F": ["###", "#..", "##.", "#..", "#.."],
  "G": [".##", "#..", "#.#", "#.#", ".##"],
  "H": ["#.#", "#.#", "###", "#.#", "#.#"],
  "I": ["###", ".#.", ".#.", ".#.", "###"],
  "J": ["..#", "..#", "..#", "#.#", ".#."],
  "K": ["#.#", "#.#", "##.", "#.#", "#.#"],
  "L": ["#..", "#..", "#..", "#..", "###"],
  "M": ["#.#", "###", "###", "#.#", "#.#"],
  "N": ["##.", "#.#", "#.#", "#.#", "#.#"],
  "O": [".#.", "#.#", "#.#", "#.#", ".#."],
  "P": ["##.", "#.#", "##.", "#..", "#.."],
  "Q": [".#.", "#.#", "#.#", "##.", ".##"],
  "R": ["##.", "#.#", "##.", "#.#", "#.#"],
  "S": [".##", "#..", ".#.", "..#", "##."],
  "T": ["###", ".#.", ".#.", ".#.", ".#."],
  "U": ["#.#", "#.#", "#.#", "#.#", "###"],
  "V": ["#.#", "#.#", "#.#", "#.#", ".#."],
  "W": ["#.#", "#.#", "###", "###", "#.#"],
  "X": ["#.#", "#.#", ".#.", "#.#", "#.#"],
  "Y": ["#.#", "#.#", ".#.", ".#.", ".#."],
  "Z": ["###", "..#", ".#.", "#..", "###"],
  " ": ["...", "...", "...", "...", "..."]
};

var yearTextInput = document.getElementById("yearTextInput");
var colorModeSelect = document.getElementById("colorModeSelect");
var asciiPreview = document.getElementById("asciiPreview");
var totalSecondsText = document.getElementById("totalSecondsText");
var shutterSecondsText = document.getElementById("shutterSecondsText");
var armButton = document.getElementById("armButton");
var statusLine = document.getElementById("statusLine");

function validateYearText(yearText) {
  if (yearText.length === 0) {
    return "Please type at least one digit.";
  }
  if (yearText.length > MAXIMUM_TEXT_LENGTH) {
    return "The text is too long: at most " + MAXIMUM_TEXT_LENGTH + " digits.";
  }
  for (var characterIndex = 0; characterIndex < yearText.length; characterIndex++) {
    var character = yearText.charAt(characterIndex);
    if (!CHARACTER_FONT.hasOwnProperty(character)) {
      return "The character '" + character + "' is not supported. Use 0-9, A-Z and space.";
    }
  }
  return "";
}

function buildWalkNumberForCell(column, row) {
  var walkNumberBeforeThisColumn = column * NUMBER_OF_ROWS_PER_DIGIT;
  if (column % 2 === 0) {
    return walkNumberBeforeThisColumn + row + 1;
  }
  return walkNumberBeforeThisColumn + (NUMBER_OF_ROWS_PER_DIGIT - row);
}

function padCellTextToTwoCharacters(cellText) {
  if (cellText.length < 2) {
    return " " + cellText;
  }
  return cellText;
}

function buildAsciiPreview(yearText) {
  var previewLines = [];
  for (var row = 0; row < NUMBER_OF_ROWS_PER_DIGIT; row++) {
    var digitPartsOfThisLine = [];
    for (var digitIndex = 0; digitIndex < yearText.length; digitIndex++) {
      var digitRows = CHARACTER_FONT[yearText.charAt(digitIndex)];
      var cellTexts = [];
      for (var column = 0; column < NUMBER_OF_COLUMNS_PER_DIGIT; column++) {
        if (digitRows[row].charAt(column) === "#") {
          cellTexts.push(padCellTextToTwoCharacters(String(buildWalkNumberForCell(column, row))));
        } else {
          cellTexts.push(" .");
        }
      }
      digitPartsOfThisLine.push(cellTexts.join(" "));
    }
    previewLines.push(digitPartsOfThisLine.join("   "));
  }
  return previewLines.join("\n");
}

function readArmRequestFromPage() {
  return {
    year_text: yearTextInput.value.toUpperCase(),
    color_mode: colorModeSelect.value
  };
}

function computeTotalRunMilliseconds(yearText) {
  var numberOfDigits = yearText.length;
  var numberOfPositions = numberOfDigits * POSITIONS_PER_DIGIT;
  var numberOfGaps = numberOfDigits - 1;
  return COUNTDOWN_MILLISECONDS + numberOfPositions * SLOT_MILLISECONDS + numberOfGaps * GAP_MILLISECONDS;
}

function updatePageFromInputs() {
  var armRequest = readArmRequestFromPage();
  var errorMessage = validateYearText(armRequest.year_text);
  if (errorMessage !== "") {
    asciiPreview.textContent = errorMessage;
    totalSecondsText.textContent = "-";
    shutterSecondsText.textContent = "-";
    armButton.disabled = true;
    return;
  }
  armButton.disabled = false;
  asciiPreview.textContent = buildAsciiPreview(armRequest.year_text);
  var totalRunMilliseconds = computeTotalRunMilliseconds(armRequest.year_text);
  totalSecondsText.textContent = (totalRunMilliseconds / 1000).toFixed(1);
  shutterSecondsText.textContent = String(Math.ceil(totalRunMilliseconds / 1000) + EXTRA_SHUTTER_SECONDS);
}

function sendArmRequestToBoard(armRequest) {
  return fetch(ARM_ENDPOINT_PATH, {
    method: "POST",
    headers: { "Content-Type": "application/json" },
    body: JSON.stringify(armRequest)
  }).then(function (response) {
    if (!response.ok) {
      throw new Error("server answered HTTP " + response.status);
    }
    return response.json();
  });
}

function showArmResponse(armResponse) {
  if (armResponse.ok) {
    statusLine.textContent = armResponse.message;
  } else {
    statusLine.textContent = "Not armed: " + armResponse.message;
  }
}

function handleArmButtonClick() {
  armButton.disabled = true;
  statusLine.textContent = "Arming...";
  sendArmRequestToBoard(readArmRequestFromPage()).then(function (armResponse) {
    showArmResponse(armResponse);
    armButton.disabled = false;
  }).catch(function (error) {
    statusLine.textContent = "Could not reach the board: " + error.message;
    armButton.disabled = false;
  });
}

yearTextInput.addEventListener("input", updatePageFromInputs);
colorModeSelect.addEventListener("change", updatePageFromInputs);
armButton.addEventListener("click", handleArmButtonClick);

updatePageFromInputs();
