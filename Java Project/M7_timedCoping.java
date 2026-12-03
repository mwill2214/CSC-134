// ============================================================================
// M7_timedCoping.java
// Author : Myra Williamsmyra- Fayetteville Technical Community College
// Purpose: Adds 4 numbers using a Swing GUI, with a Welcome message at the
//          start, a Thank You message (using the user's name) at the end,
//          menus (File / Calculator / Help), and a Basic Calculator.
// ============================================================================

// ---- IMPORTS: pull in the library classes this program uses ----
import javax.swing.*;                        // Swing GUI parts: JFrame, JButton, JMenu, JOptionPane...
import java.awt.*;                           // Layouts (BorderLayout, GridLayout), Font, GraphicsEnvironment
import java.awt.event.KeyEvent;              // Keyboard shortcuts for menus (Alt+F, Alt+C, Alt+H)
import java.awt.event.WindowAdapter;         // Lets us react to the window's close (X) button
import java.awt.event.WindowEvent;           // The event object passed when the window closes
import java.util.Scanner;                    // Reads typed input in text mode (no-display fallback)

/**
 * M7_timedCoping
 *
 * HOW THE PROGRAM FLOWS:
 *  1. main() shows a Welcome dialog that asks for the user's name.
 *  2. The main window opens: enter 4 numbers, then click Calculate.
 *  3. The menus give extra options (Clear, Basic Calculator, Help).
 *  4. File > Exit (or the window's X button) shows a Thank You message
 *     that uses the user's name, then the program ends.
 *
 * The class "extends JFrame", which means this class IS the main window.
 * The file name must match this class name exactly: M7_timedCoping.java
 */
public class M7_timedCoping extends JFrame {

    // ---------- FIELDS (data the window keeps for its whole life) ----------

    // The name typed in the Welcome dialog. "final" = set once, never changed.
    private final String userName;

    // An array holding the 4 text boxes where the user types numbers.
    private final JTextField[] numberFields = new JTextField[4];

    // The label that displays the sum. It starts out showing "Sum: ".
    private final JLabel resultLabel = new JLabel("Sum: ");

    // ---------- CONSTRUCTOR (runs once when the window is created) ----------
    public M7_timedCoping(String userName) {
        this.userName = userName;                 // Save the name for greeting and Thank You

        setTitle("Sum of 4 Numbers");             // Text shown in the window's title bar
        setSize(380, 300);                        // Window width x height in pixels
        setLocationRelativeTo(null);              // null = center the window on the screen

        // DO_NOTHING_ON_CLOSE stops Java from closing instantly when X is clicked.
        // We run our own code instead so the Thank You message always appears.
        setDefaultCloseOperation(DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                exitProgram();                    // X button behaves the same as File > Exit
            }
        });

        setJMenuBar(buildMenuBar());              // Attach the menu bar to the top of the window
        add(buildMainPanel());                    // Put the input boxes and buttons in the window
    }

    // ---------- MENU BAR ----------
    // Builds the File, Calculator, and Help menus and returns the finished bar.
    private JMenuBar buildMenuBar() {
        JMenuBar menuBar = new JMenuBar();        // The strip across the top of the window

        // ----- File menu -----
        JMenu fileMenu = new JMenu("File");
        fileMenu.setMnemonic(KeyEvent.VK_F);      // Alt+F opens this menu

        // Each JMenuItem uses a lambda "e -> method()" meaning:
        // "when this item is clicked, run that method."
        JMenuItem calcItem = new JMenuItem("Calculate");
        calcItem.addActionListener(e -> calculateSum());

        JMenuItem clearItem = new JMenuItem("Clear");
        clearItem.addActionListener(e -> clearFields());

        JMenuItem exitItem = new JMenuItem("Exit");
        exitItem.addActionListener(e -> exitProgram());   // Shows Thank You, then quits

        fileMenu.add(calcItem);
        fileMenu.add(clearItem);
        fileMenu.addSeparator();                  // A thin line to separate Exit from the others
        fileMenu.add(exitItem);

        // ----- Calculator menu -----
        JMenu calcMenu = new JMenu("Calculator");
        calcMenu.setMnemonic(KeyEvent.VK_C);      // Alt+C

        JMenuItem basicItem = new JMenuItem("Basic Calculator");
        basicItem.addActionListener(e -> showBasicCalculator());
        calcMenu.add(basicItem);

        // ----- Help menu -----
        JMenu helpMenu = new JMenu("Help");
        helpMenu.setMnemonic(KeyEvent.VK_H);      // Alt+H

        JMenuItem howItem = new JMenuItem("How It Works");
        howItem.addActionListener(e -> showHowItWorks());
        helpMenu.add(howItem);

        // Add the menus to the bar in the order they appear left to right
        menuBar.add(fileMenu);
        menuBar.add(calcMenu);
        menuBar.add(helpMenu);
        return menuBar;
    }

    // ---------- MAIN PANEL ----------
    // Builds the center of the window: greeting, 4 input boxes, button, result.
    private JPanel buildMainPanel() {
        // BorderLayout splits the panel into NORTH, CENTER, and SOUTH areas.
        // The (10, 10) is the gap in pixels between areas.
        JPanel panel = new JPanel(new BorderLayout(10, 10));
        panel.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));  // Padding around edges

        // NORTH: a greeting that uses the name from the Welcome dialog
        JLabel greeting = new JLabel("Hello, " + userName + "! Enter 4 numbers:", SwingConstants.CENTER);
        greeting.setFont(greeting.getFont().deriveFont(Font.BOLD, 14f));
        panel.add(greeting, BorderLayout.NORTH);

        // CENTER: a grid with 4 rows and 2 columns (label on left, text box on right)
        JPanel inputPanel = new JPanel(new GridLayout(4, 2, 8, 8));
        for (int i = 0; i < 4; i++) {
            inputPanel.add(new JLabel("Number " + (i + 1) + ":"));   // "Number 1:", "Number 2:"...
            numberFields[i] = new JTextField();                      // Create the box
            inputPanel.add(numberFields[i]);                         // Place it in the grid
        }
        panel.add(inputPanel, BorderLayout.CENTER);

        // SOUTH: the Calculate button with the result label under it
        JPanel bottom = new JPanel(new GridLayout(2, 1, 5, 5));
        JButton calcButton = new JButton("Calculate");
        calcButton.addActionListener(e -> calculateSum());           // Click = add the numbers
        resultLabel.setHorizontalAlignment(SwingConstants.CENTER);
        resultLabel.setFont(resultLabel.getFont().deriveFont(Font.BOLD, 14f));
        bottom.add(calcButton);
        bottom.add(resultLabel);
        panel.add(bottom, BorderLayout.SOUTH);

        return panel;
    }

    // ---------- ACTIONS (what happens when buttons/menu items are used) ----------

    // Reads the 4 boxes, adds them up, and shows the sum.
    private void calculateSum() {
        double sum = 0;                           // Running total; "double" allows decimals
        try {
            // Loop through each text box
            for (JTextField field : numberFields) {
                // getText() returns the typed text; trim() removes extra spaces;
                // parseDouble() converts the text into a number.
                // If the text is not a number, Java throws NumberFormatException.
                sum += Double.parseDouble(field.getText().trim());
            }
            // Show whole numbers without ".0" (so 10.0 displays as 10).
            // (long) cuts off the decimal. We skip this if the sum is infinite.
            String shown = (sum == Math.floor(sum) && !Double.isInfinite(sum))
                    ? String.valueOf((long) sum)
                    : String.valueOf(sum);
            resultLabel.setText("Sum: " + shown); // Display the answer
        } catch (NumberFormatException ex) {
            // Runs when a box is empty or has letters: show an error pop-up
            JOptionPane.showMessageDialog(this,
                    "Please enter a valid number in all 4 fields.",
                    "Invalid Input", JOptionPane.ERROR_MESSAGE);
        }
    }

    // Empties all 4 boxes and resets the result label.
    private void clearFields() {
        for (JTextField field : numberFields) {
            field.setText("");                    // Blank out each box
        }
        resultLabel.setText("Sum: ");
        numberFields[0].requestFocus();           // Put the cursor back in the first box
    }

    // ---------- BASIC CALCULATOR ----------

    // The math logic for the Basic Calculator. It is "static" so both the GUI
    // and the text-mode fallback can call it. It RETURNS a message (String)
    // instead of printing, so each mode can show it its own way.
    private static String compute(double num1, char operator, double num2) {
        double result;
        switch (operator) {                       // Pick the math based on the operator typed/chosen
            case '+':
                result = num1 + num2;
                return "Result: " + result;
            case '-':
                result = num1 - num2;
                return "Result: " + result;
            case '*':
                result = num1 * num2;
                return "Result: " + result;
            case '/':
                // Dividing by zero is not allowed, so check first and return an error
                if (num2 == 0) {
                    return "Error: Cannot divide by zero.";
                }
                result = num1 / num2;
                return "Result: " + result;
            default:
                // Any other character is not a valid operator
                return "Error: Invalid operator entered.";
        }
    }

    // Opens the Basic Calculator pop-up window (GUI version).
    private void showBasicCalculator() {
        // "true" makes the dialog modal: the main window is locked until it closes.
        JDialog dialog = new JDialog(this, "Basic Calculator", true);
        dialog.setSize(340, 260);
        dialog.setLocationRelativeTo(this);       // Center it over the main window

        // Input controls: two text boxes and a dropdown of operators
        JTextField num1Field = new JTextField();
        JTextField num2Field = new JTextField();
        JComboBox<String> opBox = new JComboBox<>(new String[]{"+", "-", "*", "/"});
        JLabel resultOut = new JLabel("Result: ", SwingConstants.CENTER);
        resultOut.setFont(resultOut.getFont().deriveFont(Font.BOLD, 14f));

        // Grid of 3 rows x 2 columns: label on the left, control on the right
        JPanel inputs = new JPanel(new GridLayout(3, 2, 8, 8));
        inputs.add(new JLabel("First number:"));
        inputs.add(num1Field);
        inputs.add(new JLabel("Operator:"));
        inputs.add(opBox);
        inputs.add(new JLabel("Second number:"));
        inputs.add(num2Field);

        // The Calculate button reads the controls and calls compute()
        JButton calcBtn = new JButton("Calculate");
        calcBtn.addActionListener(e -> {
            try {
                double a = Double.parseDouble(num1Field.getText().trim());   // First number
                double b = Double.parseDouble(num2Field.getText().trim());   // Second number
                // getSelectedItem() gives the chosen operator as text; charAt(0) turns it into a char
                char op = ((String) opBox.getSelectedItem()).charAt(0);
                resultOut.setText(compute(a, op, b));                        // Show the answer or error
            } catch (NumberFormatException ex) {
                JOptionPane.showMessageDialog(dialog,
                        "Please enter valid numbers in both fields.",
                        "Invalid Input", JOptionPane.ERROR_MESSAGE);
            }
        });

        JPanel bottom = new JPanel(new GridLayout(2, 1, 5, 5));
        bottom.add(calcBtn);
        bottom.add(resultOut);

        JPanel panel = new JPanel(new BorderLayout(10, 10));
        panel.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));
        panel.add(inputs, BorderLayout.CENTER);
        panel.add(bottom, BorderLayout.SOUTH);

        dialog.add(panel);
        dialog.setVisible(true);                  // Show it (code pauses here until it is closed)
    }

    // ---------- HELP ----------

    // Pop-up that explains how to use the program (Help > How It Works).
    private void showHowItWorks() {
        JOptionPane.showMessageDialog(this,
                "How it works:\n"
                + "1. Type a number into each of the 4 boxes.\n"
                + "2. Click Calculate (or File > Calculate).\n"
                + "3. The program adds the 4 values and shows the sum.\n"
                + "4. File > Clear resets the boxes.\n"
                + "5. Calculator > Basic Calculator does +, -, *, / on two numbers.\n"
                + "6. File > Exit ends the program with a Thank You message.",
                "How It Works", JOptionPane.INFORMATION_MESSAGE);
    }

    // ---------- EXIT ----------

    // Shows the Thank You message using the user's name, then ends the program.
    // Called by both File > Exit and the window's X button.
    private void exitProgram() {
        JOptionPane.showMessageDialog(this,
                "Thank you, " + userName + ", for using the Sum Calculator. Goodbye!",
                "Thank You", JOptionPane.INFORMATION_MESSAGE);
        dispose();                                // Close and release the window
        System.exit(0);                           // End the program (0 = ended normally)
    }

    // ---------- TEXT-MODE FALLBACK ----------
    // GitHub Codespaces and other remote terminals have no screen, so Swing
    // would throw a HeadlessException. In that case the program runs this
    // text version, which follows the same steps: Welcome, menu, Thank You.
    private static void runConsole() {
        Scanner in = new Scanner(System.in);      // Reads what the user types in the terminal

        // Welcome message + ask for the name
        System.out.println("Welcome to the Sum Calculator!");
        System.out.print("Please enter your name: ");
        String name = in.nextLine().trim();
        if (name.isEmpty()) {
            name = "User";                        // Default if nothing was typed
        }

        boolean running = true;                   // The loop keeps going until this becomes false
        while (running) {
            System.out.println("\nMenu:  1) Sum of 4 Numbers   2) Basic Calculator   3) Exit");
            System.out.print("Choose: ");
            String choice = in.nextLine().trim();

            if (choice.equals("1")) {
                // ----- Option 1: add 4 numbers -----
                try {
                    double sum = 0;
                    for (int i = 1; i <= 4; i++) {
                        System.out.print("Number " + i + ": ");
                        sum += Double.parseDouble(in.nextLine().trim());
                    }
                    // Hide ".0" on whole numbers, same as the GUI version
                    String shown = (sum == Math.floor(sum)) ? String.valueOf((long) sum) : String.valueOf(sum);
                    System.out.println("Sum: " + shown);
                } catch (NumberFormatException ex) {
                    System.out.println("Please enter valid numbers.");
                }
            } else if (choice.equals("2")) {
                // ----- Option 2: basic calculator (two numbers and an operator) -----
                try {
                    System.out.print("Enter the first number: ");
                    double num1 = Double.parseDouble(in.nextLine().trim());
                    System.out.print("Enter an operator (+, -, *, /): ");
                    String opText = in.nextLine().trim();
                    // Use the first character typed; a space if nothing was typed
                    char operator = opText.isEmpty() ? ' ' : opText.charAt(0);
                    System.out.print("Enter the second number: ");
                    double num2 = Double.parseDouble(in.nextLine().trim());
                    System.out.println(compute(num1, operator, num2));   // Same math as the GUI
                } catch (NumberFormatException ex) {
                    System.out.println("Please enter valid numbers.");
                }
            } else if (choice.equals("3")) {
                running = false;                  // Leave the loop = exit
            } else {
                System.out.println("Invalid choice.");
            }
        }

        // Thank You message that uses the user's name
        System.out.println("Thank you, " + name + ", for using the Sum Calculator. Goodbye!");
    }

    // ---------- ENTRY POINT ----------
    // Java starts running the program here.
    public static void main(String[] args) {
        // isHeadless() is true when there is no screen (like Codespaces).
        // In that case, use the text version and stop.
        if (GraphicsEnvironment.isHeadless()) {
            runConsole();
            return;
        }

        // Swing windows should be created on the Event Dispatch Thread.
        // invokeLater() schedules this code to run there safely.
        SwingUtilities.invokeLater(() -> {
            // WELCOME message: a pop-up that asks for the user's name
            String name = JOptionPane.showInputDialog(null,
                    "Welcome to the Sum Calculator!\nPlease enter your name:",
                    "Welcome", JOptionPane.QUESTION_MESSAGE);

            // Cancel (null) or blank input falls back to a default name
            if (name == null || name.trim().isEmpty()) {
                name = "User";
            }

            // Create the main window with the name and show it
            new M7_timedCoping(name.trim()).setVisible(true);
        });
    }
}