import javax.swing.*;
import java.awt.*;
import java.awt.event.KeyEvent;
import java.awt.event.WindowAdapter;
import java.awt.event.WindowEvent;

/**
 * M7_TimedCoding
 * Calculates the sum of 4 numbers using a Swing GUI.
 *
 * Flow:
 *  1. Welcome message asks for the user's name.
 *  2. Main window: enter 4 numbers, click Calculate (or File > Calculate).
 *  3. File > Exit (or closing the window) shows a Thank You message
 *     using the user's name, then the program ends.
 */
public class M7_TimedCoding extends JFrame {

    private final String userName;
    private final JTextField[] numberFields = new JTextField[4];
    private final JLabel resultLabel = new JLabel("Sum: ");

    public M7_TimedCoding(String userName) {
        this.userName = userName;

        setTitle("Sum of 4 Numbers");
        setSize(380, 300);
        setLocationRelativeTo(null);
        // We handle closing ourselves so the Thank You message always shows
        setDefaultCloseOperation(DO_NOTHING_ON_CLOSE);
        addWindowListener(new WindowAdapter() {
            @Override
            public void windowClosing(WindowEvent e) {
                exitProgram();
            }
        });

        setJMenuBar(buildMenuBar());
        add(buildMainPanel());
    }

    // ---------- Menu bar ----------
    private JMenuBar buildMenuBar() {
        JMenuBar menuBar = new JMenuBar();

        // File menu
        JMenu fileMenu = new JMenu("File");
        fileMenu.setMnemonic(KeyEvent.VK_F);

        JMenuItem calcItem = new JMenuItem("Calculate");
        calcItem.addActionListener(e -> calculateSum());

        JMenuItem clearItem = new JMenuItem("Clear");
        clearItem.addActionListener(e -> clearFields());

        JMenuItem exitItem = new JMenuItem("Exit");
        exitItem.addActionListener(e -> exitProgram());

        fileMenu.add(calcItem);
        fileMenu.add(clearItem);
        fileMenu.addSeparator();
        fileMenu.add(exitItem);

        // Help menu
        JMenu helpMenu = new JMenu("Help");
        helpMenu.setMnemonic(KeyEvent.VK_H);

        JMenuItem howItem = new JMenuItem("How It Works");
        howItem.addActionListener(e -> showHowItWorks());
        helpMenu.add(howItem);

        menuBar.add(fileMenu);
        menuBar.add(helpMenu);
        return menuBar;
    }

    // ---------- Main panel ----------
    private JPanel buildMainPanel() {
        JPanel panel = new JPanel(new BorderLayout(10, 10));
        panel.setBorder(BorderFactory.createEmptyBorder(15, 15, 15, 15));

        JLabel greeting = new JLabel("Hello, " + userName + "! Enter 4 numbers:", SwingConstants.CENTER);
        greeting.setFont(greeting.getFont().deriveFont(Font.BOLD, 14f));
        panel.add(greeting, BorderLayout.NORTH);

        JPanel inputPanel = new JPanel(new GridLayout(4, 2, 8, 8));
        for (int i = 0; i < 4; i++) {
            inputPanel.add(new JLabel("Number " + (i + 1) + ":"));
            numberFields[i] = new JTextField();
            inputPanel.add(numberFields[i]);
        }
        panel.add(inputPanel, BorderLayout.CENTER);

        JPanel bottom = new JPanel(new GridLayout(2, 1, 5, 5));
        JButton calcButton = new JButton("Calculate");
        calcButton.addActionListener(e -> calculateSum());
        resultLabel.setHorizontalAlignment(SwingConstants.CENTER);
        resultLabel.setFont(resultLabel.getFont().deriveFont(Font.BOLD, 14f));
        bottom.add(calcButton);
        bottom.add(resultLabel);
        panel.add(bottom, BorderLayout.SOUTH);

        return panel;
    }

    // ---------- Actions ----------
    private void calculateSum() {
        double sum = 0;
        try {
            for (JTextField field : numberFields) {
                sum += Double.parseDouble(field.getText().trim());
            }
            // Show whole numbers without ".0"
            String shown = (sum == Math.floor(sum) && !Double.isInfinite(sum))
                    ? String.valueOf((long) sum)
                    : String.valueOf(sum);
            resultLabel.setText("Sum: " + shown);
        } catch (NumberFormatException ex) {
            JOptionPane.showMessageDialog(this,
                    "Please enter a valid number in all 4 fields.",
                    "Invalid Input", JOptionPane.ERROR_MESSAGE);
        }
    }

    private void clearFields() {
        for (JTextField field : numberFields) {
            field.setText("");
        }
        resultLabel.setText("Sum: ");
        numberFields[0].requestFocus();
    }

    private void showHowItWorks() {
        JOptionPane.showMessageDialog(this,
                "How it works:\n"
                + "1. Type a number into each of the 4 boxes.\n"
                + "2. Click Calculate (or File > Calculate).\n"
                + "3. The program adds the 4 values and shows the sum.\n"
                + "4. File > Clear resets the boxes.\n"
                + "5. File > Exit ends the program with a Thank You message.",
                "How It Works", JOptionPane.INFORMATION_MESSAGE);
    }

    private void exitProgram() {
        JOptionPane.showMessageDialog(this,
                "Thank you, " + userName + ", for using the Sum Calculator. Goodbye!",
                "Thank You", JOptionPane.INFORMATION_MESSAGE);
        dispose();
        System.exit(0);
    }

    // ---------- Entry point ----------
    public static void main(String[] args) {
        SwingUtilities.invokeLater(() -> {
            // Welcome message asking for the user's name
            String name = JOptionPane.showInputDialog(null,
                    "Welcome to the Sum Calculator!\nPlease enter your name:",
                    "Welcome", JOptionPane.QUESTION_MESSAGE);

            // Cancel or blank input falls back to a default name
            if (name == null || name.trim().isEmpty()) {
                name = "User";
            }

            new M7_TimedCoding(name.trim()).setVisible(true);
        });
    }
}